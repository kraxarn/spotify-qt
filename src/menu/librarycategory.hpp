#pragma once

#include "lib/enum/librarysortorder.hpp"

#include <QMenu>

namespace Menu
{
	class LibraryCategory final : public QMenu
	{
		Q_OBJECT

	public:
		LibraryCategory(LibrarySortOrder sortOrder, QWidget *parent);

	signals:
		void sortOrderChanged(LibrarySortOrder sortOrder);

	private:
		void onTriggered(QAction *action);
	};
}
