#include <common.h>

void main_loop();
void hal_init();

int
main(void) {
	Log("game start!");
_sbrk(0);
  hal_init();
	main_loop();

	return 0;
}
