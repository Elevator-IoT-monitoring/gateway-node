#include "cli.hpp"
#include "util.hpp"

static std::unordered_map<std::string, CommandCallback> commands;
static std::vector<std::string> commandNames;

static void processCommandLine(String commandLine)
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

		if (commands.find(name.c_str()) != commands.end())
		{
			commands[name.c_str()](arguments);
			return;
		}
		else
		{
			Serial.printf("Unknown command: '%s'.\n", name.c_str());
		}
	}

	Serial.printf("Try 'help'.\n");
}

void cli::setup()
{
	addCommand("help", [&](CommandArguments arguments)
	{
		Serial.printf("Available commands:");
		for (const std::string &name : commandNames)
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

void cli::addCommand(std::string name, CommandCallback callback)
{
	commands[name] = callback;
	commandNames.push_back(name);
}