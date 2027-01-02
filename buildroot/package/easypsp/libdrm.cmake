# libdrm's headers, which the sources take without its folder. Not as a -I in CMAKE_C_FLAGS: CMake's compiler check would
# record that folder as the compiler's own, and ccache would hand its answer to other packages, which then lose theirs
include_directories(${CMAKE_SYSROOT}/usr/include/libdrm)
