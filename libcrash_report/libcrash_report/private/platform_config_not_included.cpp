// Not a test: the input of the test
// libcrash_report.private.platform_config.not-included in
// libcrash_report/CMakeLists.txt, which passes only if this file does not
// compile. It reads a flag without including
// <libcrash_report/private/platform_config.hpp>, the mistake that an #ifdef or
// a flag defined as 0 or 1 would let pass (rule PLAT-5).
#if LIBCRASH_REPORT_IS(OS_LINUX)
int main() { return 0; }
#endif
