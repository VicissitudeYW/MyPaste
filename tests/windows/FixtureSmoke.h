// input: An initialized QApplication and an explicit RuntimeProfile test profile.
// output: Runs synthetic desktop integration checks and writes a JSON report.
// pos: Optional Windows regression entry point, excluded from normal builds.
// update: Keep tests/windows/README.md and the verification wrapper in sync.
#ifndef MPASTE_FIXTURESMOKE_H
#define MPASTE_FIXTURESMOKE_H

class QApplication;
int runFixtureSmoke(QApplication &app);

#endif
