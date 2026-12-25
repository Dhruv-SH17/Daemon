#pragma once

// in_session(minute, open, close) calls the version being tested.
void check_session(auto in_session, auto& expect) {
    // A day session, 9:30 to 16:00.
    expect(!in_session(569, 570, 960), "the minute before the open");
    expect(in_session(570, 570, 960), "the open is included");
    expect(in_session(959, 570, 960), "the last minute");
    expect(!in_session(960, 570, 960), "the close is excluded");

    // Through midnight, 18:00 to 17:00.
    expect(!in_session(1079, 1080, 1020), "the minute before an overnight open");
    expect(in_session(1080, 1080, 1020), "an overnight open is included");
    expect(in_session(1439, 1080, 1020), "just before midnight");
    expect(in_session(0, 1080, 1020), "midnight");
    expect(in_session(1019, 1080, 1020), "the last minute of an overnight session");
    expect(!in_session(1020, 1080, 1020), "an overnight close is excluded");

    // Never open.
    expect(!in_session(570, 570, 570), "an empty session, on its own minute");
    expect(!in_session(700, 570, 570), "an empty session, later");
    expect(!in_session(100, 570, 570), "an empty session, earlier");
}
