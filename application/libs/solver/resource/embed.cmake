# Turns a binary file into a C++ header: cmake -DINPUT=... -DOUTPUT=... -P embed.cmake
file(READ ${INPUT} bytes HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
file(SIZE ${INPUT} size)
file(WRITE ${OUTPUT} "#include <array>\ninline constexpr std::array<unsigned char, ${size}> PERSON_DETECTOR_WEIGHTS {${bytes}};\n")
