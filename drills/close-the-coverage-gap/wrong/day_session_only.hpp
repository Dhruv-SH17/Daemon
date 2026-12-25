#pragma once

void check_session(auto in_session, auto& expect) {
    expect(!in_session(569, 570, 960), "before the open");
    expect(in_session(570, 570, 960), "the open");
    expect(in_session(959, 570, 960), "the last minute");
    expect(!in_session(960, 570, 960), "the close");
    expect(in_session(1200, 1080, 1020), "overnight");
}
