#include "kernel/types.h"
#include "user/user.h"

extern char *environ[];

int
main(void)
{
  for (int i = 0; environ[i]; i++)
    printf("%s\n", environ[i]);
  exit(0);
}
