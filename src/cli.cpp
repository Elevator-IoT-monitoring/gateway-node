#include "cli.hpp"
#include "util.hpp"

static std::unordered_map<std::string, CommandCallback> commands;
static std::vector<String> commandNames;

void cli::setup()
{
	addCommand("help", [&](CommandInfo info)
	{
		Serial.printf("Available commands:");
		for (const String &name : commandNames)
		{
			Serial.printf(" %s", name.c_str());
		}
		Serial.printf("\n");
	});
}

void cli::loop()
{
	static String commandLine;

	if (Serial.available())
	{
		char c = Serial.read();
		Serial.write(c);

		switch (c)
		{
			case '\n':
			{
				processCommandLine(commandLine);
				commandLine = "";
				break;
			}
			case '\b':
			{
				if (commandLine.length() > 0)
				{
					commandLine.remove(commandLine.length() - 1);
					Serial.print(" \b");
				}
				break;
			}
			default:
			{
				commandLine += c;
				break;
			}
		}
	}
}

void cli::addCommand(String name, CommandCallback callback)
{
	commands[std::string(name.c_str())] = callback;
	commandNames.push_back(name);
}

void cli::processCommandLine(String commandLine)
{
	commandLine.trim();
	Serial.printf("Processing command line: '%s'\n", commandLine.c_str());

	std::vector<String> tokens = util::vectorFilter(util::stringSplit(commandLine, " "),
		[](const String &element)
		{
			return !element.isEmpty();
		}
	);

	if (!tokens.empty())
	{
		for (String &string : tokens)
		{
			string.trim();
		}

		String name = tokens[0];
		std::vector<String> arguments(tokens.begin() + 1, tokens.end());

		const char *name_c_str = name.c_str();

		if (commands.find(name_c_str) != commands.end())
		{
			CommandInfo info;
			info.name = name;
			info.arguments = arguments;
			commands[name_c_str](info);
			return;
		}
		else
		{
			Serial.printf("Unknown command: '%s'.\n", name_c_str);
		}
	}

	Serial.printf("Try 'help'.\n");
}