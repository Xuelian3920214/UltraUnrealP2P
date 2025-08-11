#include "Static.h"

#include <ctime>
#include <cstdlib>

std::vector<std::string> Static::BreakString(const std::string& Str, const std::string& Breaker)
{
	std::vector<std::string> value;
	std::string base_str = Str;
	while (true)
	{
		const size_t finder = base_str.find(Breaker);
		if (finder == std::string::npos)
		{
			break;
		}
		const std::string new_item = base_str.substr(0, finder);
		value.emplace_back(new_item);
		base_str = base_str.substr(finder + 1);
	}
	return value;
}

std::string Static::GenerateID()
{
	//id
	static long cur_id = 0;
	cur_id++;

	//time
	const std::string cur_time = std::to_string(std::time(nullptr));

	//char
	const std::string char_list =
		"abcdefghijklmnopqrstuvwxyz"
		"0123456789"
		"!@#$%^&*()";
	std::string cur_char;
	std::srand(cur_id);
	for (int i = 0; i < 10; ++i)
	{
		const int index = std::rand() % char_list.size();
		cur_char += char_list[index];
	}

	//final
	const std::string cur_value = std::to_string(cur_id) + "_" + cur_time + "_" + cur_char;

	//encrypt
	const std::string rtn_value = EncryptString(cur_value, "example");

	return rtn_value;
}

std::string Static::EncryptString(const std::string& InStr, const std::string& Key)
{
	std::string left = InStr.substr(0, InStr.size() / 2);
	std::string right = InStr.substr(InStr.size() / 2);

	for (char k : Key) 
	{
		std::string new_left = right;
		std::string new_right = left;
		for (size_t i = 0; i < right.size(); ++i) 
		{
			new_right[i] ^= k;
		}
		left = new_left;
		right = new_right;
	}

	return left + right;
}
