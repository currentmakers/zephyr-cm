/* SPDX-License-Identifier: Apache-2.0 */
/* The Pico SDK writes the boot ROM's XIP setup code into boot2_copyout and then
 * executes it (see CMakeLists.txt). Placed before .bss, so it claims the input
 * section first. Not zeroed: the SDK fills it before use. */
.colibri_rwx (NOLOAD) :
{
	*(.bss.boot2_copyout)
} > COLIBRI_RWX
