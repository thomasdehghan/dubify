/* The FM-1's floating-point unit stops the device on a division by zero and (to be
 * assumed) on an invalid operation, where a PC quietly makes an infinity or a
 * not-a-number. Linked into every test here, this makes the PC stop too, so that such an
 * operation fails a test instead of passing unseen.
 *
 * It cannot see everything: the FM-1's compiler also computes a division before it has
 * looked at the condition that guards it, and the PC's compilers do not. For that, every
 * division in app/dubify is written so that its divisor cannot be zero whatever the
 * conditions say, and says so in a note (checked by divisions.py). */
#define _GNU_SOURCE
#include <fenv.h>
__attribute__((constructor)) static void trap_float_faults(void) { feenableexcept(FE_DIVBYZERO | FE_INVALID); }
