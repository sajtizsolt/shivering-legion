#ifndef ARGUMENT_PARSER_H
#define ARGUMENT_PARSER_H

enum Command {
  HELP,
  INFO,
  START,
  STOP,
  STATUS,
  LISTEN
};

int isArgumentValid(const int argc, const char* argv[]);
int isForced(const int argc, const char* argv[]);

// Returns the process that listen belongs to, or 0 if it is not given.
int getParentOption(const int argc, const char* argv[]);
int getCommand(const char* argument);
void showHelp(void);
int showSystemInfo(const char* dmiPath);

#endif /* ARGUMENT_PARSER_H */
