#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct WriteBatch {
    struct Op { std::string key; std::optional<std::string> value; };  // no value: erase
    std::vector<Op> ops;

    void put(std::string key, std::string value) { ops.push_back({std::move(key), std::move(value)}); }
    void erase(std::string key) { ops.push_back({std::move(key), std::nullopt}); }
};

namespace kv {

inline void put_u32(std::string& out, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out += static_cast<char>(v >> (8 * i) & 0xFF);
}
inline void put_text(std::string& out, std::string_view s) {
    put_u32(out, static_cast<std::uint32_t>(s.size()));
    out += s;
}

// Reads from the front of a buffer. After a failed read, nothing else succeeds.
class Reader {
public:
    explicit Reader(std::string_view in) : in_(in) {}
    bool u32(std::uint32_t& v) {
        std::string_view b;
        if (!bytes(4, b)) return false;
        v = 0;
        for (std::size_t i = 0; i < 4; ++i) v |= std::uint32_t{static_cast<unsigned char>(b[i])} << (8 * i);
        return true;
    }
    bool bytes(std::size_t n, std::string_view& out) {
        if (n > in_.size()) {
            in_ = {};
            return false;
        }
        out = in_.substr(0, n);
        in_.remove_prefix(n);
        return true;
    }
    bool text(std::string& out) {
        std::uint32_t n;
        std::string_view b;
        if (!u32(n) || !bytes(n, b)) return false;
        out = b;
        return true;
    }
    std::size_t left() const { return in_.size(); }

private:
    std::string_view in_;
};

// FNV-1a, over the length as well as the payload.
inline std::uint32_t checksum(std::string_view payload) {
    std::string length;
    put_u32(length, static_cast<std::uint32_t>(payload.size()));
    std::uint32_t h = 2166136261u;
    for (const std::string_view part : {std::string_view(length), payload}) {
        for (const char c : part) h = (h ^ static_cast<unsigned char>(c)) * 16777619u;
    }
    return h;
}

// | length | checksum | payload |
inline std::string frame(std::string_view payload) {
    std::string out;
    put_u32(out, static_cast<std::uint32_t>(payload.size()));
    put_u32(out, checksum(payload));
    out += payload;
    return out;
}
inline bool read_frame(Reader& in, std::string_view& payload) {
    std::uint32_t length, sum;
    return in.u32(length) && in.u32(sum) && in.bytes(length, payload) && sum == checksum(payload);
}

inline std::string encode(const WriteBatch& batch) {
    std::string out;
    for (const auto& op : batch.ops) {
        out += op.value ? 'P' : 'E';
        put_text(out, op.key);
        if (op.value) put_text(out, *op.value);
    }
    return out;
}
inline bool decode(std::string_view payload, WriteBatch& batch) {
    Reader in(payload);
    while (in.left() > 0) {
        std::string_view kind;
        std::string key, value;
        if (!in.bytes(1, kind) || !in.text(key)) return false;
        if (kind == "E") {
            batch.erase(std::move(key));
        } else {
            if (kind != "P" || !in.text(value)) return false;
            batch.put(std::move(key), std::move(value));
        }
    }
    return true;
}

}  // namespace kv

template <class Storage>
class KvStore {
public:
    explicit KvStore(Storage& storage) : storage_(storage) {
        if (const std::string snapshot = storage_.read_snapshot(); !snapshot.empty()) {
            kv::Reader in(snapshot);
            if (!apply_next(in) || in.left() > 0) throw std::runtime_error("damaged snapshot");
        }
        const std::string log = storage_.read_log();
        kv::Reader in(log);
        std::size_t good = 0;
        while (apply_next(in)) good = log.size() - in.left();
        // Later records must follow a good one, or the next recovery would never reach them.
        if (good < log.size()) storage_.truncate_log(good);
    }

    std::optional<std::string> get(const std::string& key) const {
        const auto it = data_.find(key);
        if (it == data_.end()) return std::nullopt;
        return it->second;
    }
    std::size_t size() const { return data_.size(); }

    void put(const std::string& key, const std::string& value) {
        WriteBatch b;
        b.put(key, value);
        commit(b);
    }
    void erase(const std::string& key) {
        WriteBatch b;
        b.erase(key);
        commit(b);
    }

    void commit(const WriteBatch& batch) {
        write([&] {
            std::string records;
            for (const auto& op : batch.ops) {
                WriteBatch one;
                one.ops.push_back(op);
                records += kv::frame(kv::encode(one));
            }
            storage_.append_log(records);
            storage_.sync_log();
        });
        apply(batch);  // only once it's safe
    }

    void checkpoint() {
        WriteBatch all;
        for (const auto& [key, value] : data_) all.put(key, value);
        write([&] {
            storage_.replace_snapshot(kv::frame(kv::encode(all)));
            // A crash here is harmless: replaying the log over the snapshot ends in the same state.
            storage_.truncate_log(0);
        });
    }

private:
    template <class F>
    void write(F&& f) {
        if (failed_) throw std::runtime_error("the store stopped after a failed write");
        failed_ = true;  // stays set if f throws, because the state of the log is then unknown
        f();
        failed_ = false;
    }

    bool apply_next(kv::Reader& in) {
        std::string_view payload;
        WriteBatch batch;
        if (!kv::read_frame(in, payload) || !kv::decode(payload, batch)) return false;
        apply(batch);
        return true;
    }

    void apply(const WriteBatch& batch) {
        for (const auto& op : batch.ops) {
            if (op.value) data_[op.key] = *op.value;
            else data_.erase(op.key);
        }
    }

    Storage& storage_;
    std::map<std::string, std::string> data_;
    bool failed_ = false;
};
