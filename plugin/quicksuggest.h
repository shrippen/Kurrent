#pragma once

#include "tasklogic.h"

/** What the entry field offers after @ and #: the best names for what is typed. */
namespace QuickSuggest
{

constexpr int kMaxSuggestions = 8;

QList<TaskLogic::QuickAddSuggestion> projectSuggestions(const QString &query, const QList<TaskLogic::QuickAddProject> &projects, int tokenStart, int tokenEnd);

/** Also offers `query` itself as a new label. */
QList<TaskLogic::QuickAddSuggestion> labelSuggestions(const QString &query, const QStringList &labels, int tokenStart, int tokenEnd);

}
