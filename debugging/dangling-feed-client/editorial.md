## Finding it

**The clue in the report** is that the replay test passes. It reads the whole file in one call, so what differs on the live feed is that there's more than one call. Feed the same bytes in small pieces, and the names break at once.

**Names.** Follow the characters: socket, `buffer_`, `line`, `f.at[2]`, `Instrument::name`. Nobody copied them. A `std::string_view` in a parameter is usually fine. One in a struct that's stored needs an answer to "who owns this?".

AddressSanitizer doesn't report it when the buffer keeps its memory, because reading there is allowed. The bytes are just someone else's. A wrong value with a silent sanitizer often means memory that's been reused.

**Alerts.** Run the case with two alerts under AddressSanitizer or in a debugger, and go through the loop:

| Step | `entries_` | The loop is at |
|---|---|---|
| Start | a, b | a |
| `a` cancels itself | b | Still the first place, which now holds b |
| Next | b | The second place, which held b before: skipped or destroyed |

**The vector of subscriptions.** Put a breakpoint in `Hub::cancel`, and look at the stack: it's called from the destructor of a temporary, right after `push_back`.

## The fix

- `Instrument::name` becomes a `std::string`. The keys of `by_name_` stay views, now of that string. A key that views the message instead would be the same bug again.
- `publish` never lets the vector change under it. Cancelling marks the entry, subscribing adds to a second list, and both are dealt with after the loop.
- `Subscription` gets its own move operations.
- `SpreadAlert` can't be copied or moved.

**Why not copy the list of handlers before the loop?** The copy survives changes, but a handler that was cancelled by an earlier one is still called, perhaps on an object that's been destroyed. It also allocates for every event.

**Why not loop by index?** It avoids the invalid iterator, but still skips the entry after an erased one, and still destroys a handler while it's running.

## How to prevent it

- Test parsers with the input cut at random places. It's a few lines, and finds a whole class of bugs.
- Store owning types by default. Keep a view only with a comment that names the owner.
- If a destructor releases something, write or delete the move operations yourself, or build on a type that has them, such as `std::unique_ptr`.
- If a constructor passes `this` to someone, delete the copy and move operations.

## Follow-up questions

- **What if handlers could throw?** `publishing_` would stay true. Reset it and tidy up in the destructor of a small guard object.
- **What if a handler could publish to the same hub?** Replace the flag with a depth, and tidy up only when it returns to zero.
- **Would `std::list` fix `publish`?** Adding would be safe. Erasing the running entry would still destroy its function and the iterator that the loop needs next.
- **Copying each name costs an allocation. Does it matter?** Instruments are defined rarely, and quotes still use views, so no.
- **How could a subscription safely outlive its hub?** Let it hold a `std::weak_ptr` to state that the hub owns.

Say it aloud: "I'd check each stored view and pointer for its owner. Then I'd ask what happens to the loop if a callback changes the container."
