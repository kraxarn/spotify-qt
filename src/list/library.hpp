#pragma once

#include "lib/cache.hpp"
#include "lib/spotify/api.hpp"

#include "listitem/library.hpp"
#include "util/tooltip.hpp"

#include <QTreeWidget>

namespace List
{
	class Library: public QTreeWidget
	{
	Q_OBJECT

	public:
		Library(lib::spt::api &spotify, lib::cache &cache, const HttpClient &httpClient,
			lib::settings &settings, QWidget *parent);

		void load(QTreeWidgetItem *item);

		enum struct DataRole : int
		{
			SortOrder = 0x100,
		};

	private:
		lib::spt::api &spotify;
		lib::cache &cache;
		lib::settings &settings;
		Tooltip tooltip;

		void onClicked(QTreeWidgetItem *item, int column);
		void onDoubleClicked(QTreeWidgetItem *item, int column);
		void onExpanded(QTreeWidgetItem *item);
		void onMenuRequested(const QPoint &pos);
		void onItemEntered(QTreeWidgetItem *item, int column);

		void tracksLoaded(const lib::spt::entity &entity, const std::vector<lib::spt::track> &tracks);
		static void itemsLoaded(std::vector<ListItem::Library> &items, QTreeWidgetItem *item);
	};
}
