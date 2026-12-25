#pragma once

// in_session(minute, open, close) calls the version being tested.
void check_session(auto in_session, auto& expect) {
    expect(in_session(600, 570, 960), "10:00 is in a session from 9:30 to 16:00");
    expect(!in_session(1200, 570, 960), "20:00 isn't");
    expect(in_session(1200, 1080, 1020), "20:00 is in a session from 18:00 to 17:00");
    expect(!in_session(1050, 1080, 1020), "17:30 isn't");
    // TODO: these run every line. What do they miss?
}
