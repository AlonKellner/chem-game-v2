# (Stage 288) The screen's text_of passes its values as doubles: a format that reads an int (%d, %i, %u, %x, %c), a
# string (%s, %p) or a width or precision from its arguments (*) reads what a register held instead (on x86-64 a
# precision in the millions: a frame of minutes). Every text_of("...") literal in the lab is read for one.
#   cmake -DCHEM_LAYER_DIR=<native/game> -P check_text_of.cmake
if(NOT CHEM_LAYER_DIR)
	message(FATAL_ERROR "CHEM_LAYER_DIR is not set")
endif()

set(bad_conversion "%[-+ #0-9.]*[*diucsxXp]")

# the check's own self-test: a format of each kind it refuses is caught, one of doubles alone is not
foreach(sample "reads %.*f mL" "%d drops" "%s here" "%5.2i")
	if(NOT sample MATCHES "${bad_conversion}")
		message(FATAL_ERROR "check_text_of: its pattern misses \"${sample}\"")
	endif()
endforeach()
foreach(sample "%.2f mL" "%g mL" "%02.0f:" "%.0f%%" "%.3e")
	string(REPLACE "%%" "" plain "${sample}")
	if(plain MATCHES "${bad_conversion}")
		message(FATAL_ERROR "check_text_of: its pattern refuses \"${sample}\"")
	endif()
endforeach()

file(GLOB_RECURSE sources "${CHEM_LAYER_DIR}/*.cpp" "${CHEM_LAYER_DIR}/*.hpp")
set(found "")
foreach(source IN LISTS sources)
	file(READ "${source}" text)
	string(REGEX MATCHALL "text_of\\(\"[^\"]*\"" calls "${text}")
	foreach(call IN LISTS calls)
		string(REPLACE "%%" "" plain "${call}")
		if(plain MATCHES "${bad_conversion}")
			file(RELATIVE_PATH where "${CHEM_LAYER_DIR}" "${source}")
			string(APPEND found "\n  ${where}: ${call}")
		endif()
	endforeach()
endforeach()
if(found)
	message(FATAL_ERROR "text_of's values are doubles; these formats read an int, a string or a * from them:${found}")
endif()
message(STATUS "text_of: every format reads doubles alone")
