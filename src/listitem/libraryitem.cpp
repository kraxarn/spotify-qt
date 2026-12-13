#include "listitem/libraryitem.hpp"
#include "lib/enum/librarysortorder.hpp"

#include <QDateTime>

ListItem::LibraryItem::LibraryItem(QTreeWidgetItem *parent, const QString &string)
	: QTreeWidgetItem(parent, {string})
{
}

auto ListItem::LibraryItem::operator<(const QTreeWidgetItem &item) const -> bool
{
	const QVariant sortOrderData = parent()->data(0, 0x100);
	const auto sortOrder = static_cast<LibrarySortOrder>(sortOrderData.toInt());

	if (sortOrder == LibrarySortOrder::Default)
	{
		return data(0, static_cast<int>(DataRole::Index)).toInt()
			< item.data(0, static_cast<int>(DataRole::Index)).toInt();
	}

	if (sortOrder == LibrarySortOrder::Alphabetical)
	{
		return text(0).compare(item.text(0), Qt::CaseInsensitive) < 0;
	}

	if (sortOrder == LibrarySortOrder::RecentlyAdded)
	{
		return data(0, static_cast<int>(DataRole::AddedAt)).toDateTime()
			> item.data(0, static_cast<int>(DataRole::AddedAt)).toDateTime();
	}

	return QTreeWidgetItem::operator<(item);
}
