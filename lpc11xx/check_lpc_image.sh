#!/bin/sh
# MCUXpresso post-build check, same as lpc11xx/check_lpc_image.cmake in the CMake build, for an image starting at 0x0.
# Fails if the sum of the first eight 32 bit words (little endian, modulo 2^32) is not 0, the vector table
# checksum of the LPC111x boot ROM (UM10398 Rev. 12.4, 26.3.3, "Criterion for valid user code"), or if the word
# at address 0x2FC is one of the code read protection values (UM10398 Rev. 12.4, 26.3.8, "Code read protection").
# CRP3 disables SWD and ISP permanently.
# MCUXpresso ignores the exit code of post-build steps. Therefore the error line has the GCC format,
# which marks the build as failed, and the .axf is removed, so it can not be flashed and the next build
# links again. Needs only arm-none-eabi-objcopy and od (busybox of MCUXpresso on Windows).
#
# Called from the post-build steps of the MCUXpresso projects:
#   sh "${workspace_loc:/${ProjName}/src/lpc11xx}/check_lpc_image.sh" "${BuildArtifactFileName}"
#
# Usage: sh check_lpc_image.sh <image.axf>

axf="$1"
bin="${axf}.crp.bin"
if ! arm-none-eabi-objcopy -O binary "${axf}" "${bin}"; then
    echo "${axf}:1: error: image check: objcopy failed"
    rm -f "${axf}" "${bin}"
    exit 1
fi
size=$(wc -c < "${bin}" | tr -d ' \r\n')
if [ "${size}" -lt 32 ]; then
    echo "${axf}:1: error: the image has ${size} bytes, the vector table (32 bytes) is incomplete"
    rm -f "${axf}" "${bin}"
    exit 1
fi
# Sum of the first eight words from their bytes (little endian). The $(( )) of the busybox calculates
# with 64 bit, so the sum of eight 32 bit values does not overflow; the mask gives it modulo 2^32.
set -- $(od -v -An -tx1 -N32 "${bin}")
sum=0
while [ $# -ge 4 ]; do
    sum=$(( (sum + 0x$4$3$2$1) & 0xFFFFFFFF ))
    shift 4
done
if [ "${sum}" -ne 0 ]; then
    hex=$(printf '0x%x' "${sum}")
    echo "${axf}:1: error: the sum of the first eight words (vector table checksum) is ${hex}, must be 0x0." \
        "Check that NMI_Handler and HardFault_Handler are kept (--undefined)"
    rm -f "${axf}" "${bin}"
    exit 1
fi
# Bytes at 0x2FC..0x2FF in file order (little endian), nothing to check for images below 768 bytes
word=""
if [ "${size}" -ge 768 ]; then
    word=$(od -v -An -tx1 -j764 -N4 "${bin}" | tr -d ' \r\n')
fi
rm -f "${bin}"
case "${word}" in
    78563412 | 21436587 | 65872143 | 7073694e) # CRP1, CRP2, CRP3, NO_ISP
        echo "${axf}:1: error: the word at 0x2FC (bytes ${word}) is a code read protection value"
        rm -f "${axf}"
        exit 1
        ;;
esac
echo "Image check: ${axf} ok (vector table checksum 0x0, bytes at 0x2FC: ${word})"
