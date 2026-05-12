#include "syscall.h"

int
main()
{
    SpaceId child = Exec("../test/exec.noff");
    int status;

    if (child < 0) {
	Exit(-1);
    }

    status = Join(child);
    Exit(status);
    return 0;
}
