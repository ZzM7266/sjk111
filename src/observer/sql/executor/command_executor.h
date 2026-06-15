#pragma once

#include "common/sys/rc.h"

class SQLStageEvent;

class CommandExecutor
{
public:
  CommandExecutor()          = default;
  virtual ~CommandExecutor() = default;

  RC execute(SQLStageEvent *sql_event);
};

