/* The errno of the console's C library functions the port compiles (the "msl" group of
 * tools/build/build.py: pow sets it to EDOM for a negative base or zero to a negative power). The name is
 * the host C library's too, so the build spells it port_msl_errno there. The executable's own errno is a
 * word of .sbss at 0x80347C10; nothing of the game this port compiles reads it, so this one is apart. */
int port_msl_errno;
