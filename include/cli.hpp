#pragma once

#include <Arduino.h>
#include <unordered_map>
#include <vector>

struct CommandInfo
{
	String name;
	std::vector<String> arguments;
};

typedef std::function<void(CommandInfo)> CommandCallback;

namespace cli
{
	void setup();
	void loop();
	void addCommand(String name, CommandCallback callback);
	void processCommandLine(String commandLine);
}