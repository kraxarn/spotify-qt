#pragma once

#include <QTreeWidgetItem>

namespace ListItem
{
	class LibraryItem : public QTreeWidgetItem
	{
	public:
		LibraryItem(QTreeWidgetItem *parent, const QString &string);

		enum struct DataRole : int
		{
			Entity  = 0x100,
			Index   = 0x101,
			AddedAt = 0x102,
		};

		auto operator<(const QTreeWidgetItem &item) const -> bool override;
	};
}
