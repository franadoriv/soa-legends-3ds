/* PC build only: found before extern/sdk/include. The SDK header's own fallback for other compilers
 * defines AT_ADDRESS without a parameter, which leaves the address in the declaration. The variables
 * keep their fixed addresses through the port's symbol map (tools/build/build.py). */
#include_next <dolphin/types.h>
#undef AT_ADDRESS
#define AT_ADDRESS(address)
