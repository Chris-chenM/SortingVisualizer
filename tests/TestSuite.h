#pragma once

class TestSuite
{
public:
	int runAll();
private:
	bool check(bool ok, const char* name); 
	int failures_ = 0;
};