/* build_arm.py --fz: start the program with the VFP's flush-to-zero and default-NaN modes on, as a 3DS
 * runs its programs (FPSCR 0x03000000, read on the user's New 3DS by cpi/cpi_3ds.c), so that QEMU's run
 * shows what those modes change. Host code, ARM only. */
__attribute__((constructor)) static void port_arm_fast_modes(void)
{
    unsigned int fpscr;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    fpscr |= (1u << 24) | (1u << 25); /* FZ, DN */
    __asm__ volatile("vmsr fpscr, %0" : : "r"(fpscr));
}
