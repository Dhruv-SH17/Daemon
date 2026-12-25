#pragma once

void check_session(auto in_session, auto& expect) {
    expect(in_session(570, 570, 960), "the open");
    expect(in_session(960, 570, 960), "the close");
    expect(in_session(0, 1080, 1020), "midnight");
    expect(in_session(1020, 1080, 1020), "the overnight close");
    expect(!in_session(570, 570, 570), "empty");
}
