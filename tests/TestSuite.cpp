#include "TestSuite.h"

#include <iostream>

bool TestSuite::check(bool ok, const char* name)
{
	std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << std::endl;
	if (!ok)
	{
		failures_++;
	}
	return ok;
}

int TestSuite::runAll() {
	check(1 + 1 == 2, "smoke: 1+1");
	check(2 * 3 == 6, "smoke: 2*3");

	std::cout << "failures=" << failures_ << '\n';
	return failures_ == 0 ? 0 : 1;
}
