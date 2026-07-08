#
# 32-bit Windows XP, trying to keep the build in-line with something that can
# run via. KernelEx on Windows ME.
#
# Run with `-DCMAKE_CXX_COMPILER=clang-cl` and `-T v141_xp`
#

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_VERSION 5.1)
set(CMAKE_SYSTEM_PROCESSOR x86)

set(CMAKE_GENERATOR_PLATFORM Win32)

set(CMAKE_CREATE_WIN32_EXE "/SUBSYSTEM:WINDOWS,5.01")
set(CMAKE_CREATE_CONSOLE_EXE "/SUBSYSTEM:CONSOLE,5.01")

add_compile_definitions(
		WINVER=0x0501
		_WIN32_WINNT=0x0501
		NTDDI_VERSION=0x05010000)

add_compile_options(/arch:IA32)

add_link_options(
		/NXCOMPAT:NO
		/DYNAMICBASE:NO
		/SAFESEH:NO)

set(BOOST_USE_WINAPI_VERSION 0x0501)
set(BOOST_ASIO_DISABLE_IOCP TRUE)
