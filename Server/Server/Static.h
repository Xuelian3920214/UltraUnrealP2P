#pragma once
#include <vector>
#include <string>

class Static
{
public:
	static std::vector<std::string> BreakString(const std::string& Str, const std::string& Breaker);
	static std::string GenerateID();
	static std::string EncryptString(const std::string& InStr, const std::string& Key);
};

