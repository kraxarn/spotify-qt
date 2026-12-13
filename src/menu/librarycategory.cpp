#include "menu/librarycategory.hpp"
#include "lib/enum/librarysortorder.hpp"
#include "util/icon.hpp"

Menu::LibraryCategory::LibraryCategory(const LibrarySortOrder sortOrder, QWidget *parent)
	: QMenu(parent)
{
	QMenu *sortMenu = addMenu(
		Icon::get(QStringLiteral("view-sort-ascending")),
		QStringLiteral("Sort by")
	);

	auto *sortDefault = new QAction(QStringLiteral("Default"), sortMenu);
	sortDefault->setData(static_cast<int>(LibrarySortOrder::Default));
	sortDefault->setCheckable(true);
	sortDefault->setChecked(sortOrder == LibrarySortOrder::Default);

	auto *sortAlphabetical = new QAction(QStringLiteral("Alphabetical"), sortMenu);
	sortAlphabetical->setData(static_cast<int>(LibrarySortOrder::Alphabetical));
	sortAlphabetical->setCheckable(true);
	sortAlphabetical->setChecked(sortOrder == LibrarySortOrder::Alphabetical);

	auto *sortRecent = new QAction(QStringLiteral("Recently added"), sortMenu);
	sortRecent->setData(static_cast<int>(LibrarySortOrder::RecentlyAdded));
	sortRecent->setCheckable(true);
	sortRecent->setChecked(sortOrder == LibrarySortOrder::RecentlyAdded);

	sortMenu->addActions({sortDefault, sortAlphabetical, sortRecent});

	connect(this, &QMenu::triggered,
		this, &LibraryCategory::onTriggered);
}

void Menu::LibraryCategory::onTriggered(QAction *action)
{
	const auto sortOrder = static_cast<LibrarySortOrder>(action->data().toInt());
	emit sortOrderChanged(sortOrder);
}
