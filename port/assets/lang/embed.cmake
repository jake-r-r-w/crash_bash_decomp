# Builds the launcher's English (en.txt beside this) into the program as a string, so it's always all there with nothing beside it
# (platform/launchertext.cpp). Run by port/CMakeLists.txt: cmake -DIN=en.txt -DOUT=the .c -P embed.cmake
file(READ "${IN}" hex HEX)
string(REGEX REPLACE "(..)" "0x\\1," hex "${hex}")
file(WRITE "${OUT}.tmp" "/* Made by port/assets/lang/embed.cmake from en.txt: not to be edited */\nconst char LauncherEnglish[] = {${hex}0x00};\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different "${OUT}.tmp" "${OUT}")
file(REMOVE "${OUT}.tmp")
