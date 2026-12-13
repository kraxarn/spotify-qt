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
	sortDefault->setData(QVariant::fromValue(LibrarySortOrder::Default));
	sortDefault->setCheckable(true);
	sortDefault->setChecked(sortOrder == LibrarySortOrder::Default);

	auto *sortAlphabetical = new QAction(QStringLiteral("Alphabetical"), sortMenu);
	sortAlphabetical->setData(QVariant::fromValue(LibrarySortOrder::Alphabetical));
	sortAlphabetical->setCheckable(true);
	sortAlphabetical->setChecked(sortOrder == LibrarySortOrder::Alphabetical);

	auto *sortRecent = new QAction(QStringLiteral("Recently added"), sortMenu);
	sortRecent->setData(QVariant::fromValue(LibrarySortOrder::RecentlyAdded));
	sortRecent->setCheckable(true);
	sortRecent->setChecked(sortOrder == LibrarySortOrder::RecentlyAdded);

	sortMenu->addActions({sortDefault, sortAlphabetical, sortRecent});

	connect(this, &QMenu::triggered,
		this, &LibraryCategory::onTriggered);
}

void Menu::LibraryCategory::onTriggered(QAction *action)
{
	const auto sortOrder = action->data().value<LibrarySortOrder>();
	emit sortOrderChanged(sortOrder);
}
