#pragma once

#include <Arduino.h>
#include <unordered_map>
#include <vector>

typedef std::vector<String> CommandArguments;
typedef std::function<void(CommandArguments)> CommandCallback;

namespace cli
{
	void setup();
	void loop();
	void addCommand(std::string name, CommandCallback callback);
}