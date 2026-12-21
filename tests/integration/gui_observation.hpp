// Test-side observability only. Real game sources keep their own private
// sections; this wrapper is compiled into the test target, not into GemFlow.exe.
// It provides read/write access to the data already used by BoardWidget itself.
#pragma once
#define private public
#include "boardwidget.h"
#include "confirmdialog.h"
#include "movespage.h"
#include "timedpage.h"
#include "casualpage.h"
#include "stardialog.h"
#undef private
