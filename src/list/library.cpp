#include "list/library.hpp"
#include "mainwindow.hpp"
#include "metatypes.hpp"
#include "listitem/libraryitem.hpp"
#include "menu/librarycategory.hpp"
#include "util/datetime.hpp"
#include "util/tree.hpp"
#include "view/sidepanel/view.hpp"

#define followedArtists QStringLiteral("Followed Artists")
#define recentlyPlayed  QStringLiteral("History")
#define savedAlbums     QStringLiteral("Liked Albums")
#define savedTracks     QStringLiteral("Liked Tracks")
#define topArtists      QStringLiteral("Top Artists")
#define topTracks       QStringLiteral("Top Tracks")

List::Library::Library(lib::spt::api &spotify, lib::cache &cache,
	const HttpClient &httpClient, lib::settings &settings, QWidget *parent)
	: QTreeWidget(parent),
	spotify(spotify),
	cache(cache),
	settings(settings),
	tooltip(settings, httpClient, cache)
{
	setMouseTracking(true);

	addTopLevelItem(Tree::itemWithNoChildren(this, recentlyPlayed,
		QStringLiteral("Most recently played tracks from any device")));

	addTopLevelItem(Tree::itemWithNoChildren(this, savedTracks,
		QStringLiteral("Liked and saved tracks")));

	addTopLevelItem(Tree::itemWithNoChildren(this, topTracks,
		QStringLiteral("Most played tracks for the past 6 months")));

	QTreeWidgetItem *savedAlbumsItem = Tree::itemWithEmptyChild(this, savedAlbums,
		QStringLiteral("Liked and saved albums"));
	savedAlbumsItem->setData(0,
		static_cast<int>(DataRole::SortOrder),
		static_cast<int>(settings.general.saved_albums_order)
	);
	addTopLevelItem(savedAlbumsItem);

	addTopLevelItem(Tree::itemWithEmptyChild(this, topArtists,
		QStringLiteral("Most played artists for the past 6 months")));

	addTopLevelItem(Tree::itemWithEmptyChild(this, followedArtists,
		QStringLiteral("Artists you're currently following")));

	header()->hide();
	setCurrentItem(nullptr);

	QTreeWidget::connect(this, &QTreeWidget::itemClicked,
		this, &List::Library::onClicked);
	QTreeWidget::connect(this, &QTreeWidget::itemDoubleClicked,
		this, &List::Library::onDoubleClicked);
	QTreeWidget::connect(this, &QTreeWidget::itemExpanded,
		this, &List::Library::onExpanded);

	setContextMenuPolicy(Qt::ContextMenuPolicy::CustomContextMenu);
	QWidget::connect(this, &QWidget::customContextMenuRequested,
		this, &List::Library::onMenuRequested);

	QTreeWidget::connect(this, &QTreeWidget::itemEntered,
		this, &List::Library::onItemEntered);
}

void List::Library::load(QTreeWidgetItem *item)
{
	if (item != nullptr
		&& item->parent() == nullptr
		&& item->childCount() > 0)
	{
		item->setExpanded(true);
		return;
	}

	auto *mainWindow = MainWindow::find(parentWidget());
	if (mainWindow == nullptr || item == nullptr)
	{
		return;
	}

	mainWindow->setCurrentPlaylistItem(-1);
	if (item->parent() != nullptr)
	{
		using DataRole = ListItem::LibraryItem::DataRole;
		const QVariant &data = item->data(0, static_cast<int>(DataRole::Entity));

		if (data.canConvert<lib::spt::saved_album>())
		{
			auto *tracksList = mainWindow->findChild<List::Tracks*>();
			tracksList->load(data.value<lib::spt::saved_album>().album);
		}
		else if (data.canConvert<lib::spt::artist>())
		{
			auto *sidePanel = mainWindow->findChild<SidePanel::View *>({},
				Qt::FindDirectChildrenOnly);

			const auto artist = data.value<lib::spt::artist>();
			sidePanel->openArtist(artist.id);
		}
	}
	else
	{
		const lib::spt::entity entity{
			item->text(0).toLower().replace(' ', '_').toStdString(),
			item->text(0).toStdString(),
		};

		const auto &cacheTracks = mainWindow->loadTracksFromCache(entity.id);
		auto *songs = mainWindow->getSongsTree();

		if (cacheTracks.empty())
		{
			songs->setEnabled(false);
		}
		else
		{
			songs->load(cacheTracks);
		}

		auto callback = [this, entity](const std::vector<lib::spt::track> &tracks)
		{
			tracksLoaded(entity, tracks);
		};

		if (item->text(0) == recentlyPlayed)
		{
			spotify.recently_played(callback);
		}
		else if (item->text(0) == savedTracks)
		{
			spotify.saved_tracks(callback);
		}
		else if (item->text(0) == topTracks)
		{
			spotify.top_tracks(callback);
		}
	}
}

void List::Library::tracksLoaded(const lib::spt::entity &entity,
	const std::vector<lib::spt::track> &tracks)
{
	auto *mainWindow = MainWindow::find(parentWidget());

	if (!tracks.empty())
	{
		mainWindow->saveTracksToCache(entity.id, tracks);
		mainWindow->getSongsTree()->load(tracks);
		mainWindow->history()->push(entity);
	}
	mainWindow->getSongsTree()->setEnabled(true);
}

void List::Library::onClicked(QTreeWidgetItem *item, int /*column*/)
{
	load(item);
}

void List::Library::onDoubleClicked(QTreeWidgetItem *item, int /*column*/)
{
	auto callback = [this](const std::vector<lib::spt::track> &tracks)
	{
		// If none were found, don't do anything
		if (tracks.empty())
		{
			return;
		}

		// Get id of all tracks
		std::vector<std::string> trackIds;
		trackIds.reserve(tracks.size());
		for (const auto &track: tracks)
		{
			trackIds.push_back(lib::spt::id_to_uri("track", track.id));
		}

		// Play in context of all tracks
		this->spotify.play_tracks(0, trackIds, [](const std::string &status)
		{
			if (status.empty())
			{
				return;
			}

			StatusMessage::error(QString("Failed to start playback: %1")
				.arg(QString::fromStdString(status)));
		});
	};

	// Fetch all tracks in list
	if (item->text(0) == recentlyPlayed)
	{
		spotify.recently_played(callback);
	}
	else if (item->text(0) == savedTracks)
	{
		spotify.saved_tracks(callback);
	}
	else if (item->text(0) == topTracks)
	{
		spotify.top_tracks(callback);
	}
}

void List::Library::onExpanded(QTreeWidgetItem *item)
{
	item->takeChildren();

	if (item->text(0) == topArtists)
	{
		spotify.top_artists([item](const std::vector<lib::spt::artist> &artists)
		{
			std::vector<ListItem::Library> results;
			results.reserve(artists.size());
			for (const auto &artist: artists)
			{
				results.emplace_back(artist);
			}
			List::Library::itemsLoaded(results, item);
		});
	}
	else if (item->text(0) == savedAlbums)
	{
		spotify.saved_albums([item](const Result<lib::spt::page<lib::spt::saved_album>> &result)
		{
			if (!result.success())
			{
				StatusMessage::error(QStringLiteral("Failed to get albums: %1")
					.arg(result.message()));

				return false;
			}

			const auto &page = result.value();
			std::vector<ListItem::Library> results;
			results.reserve(page.items.size());

			for (const auto &savedAlbum: page.items)
			{
				results.emplace_back(savedAlbum);
			}

			itemsLoaded(results, item);
			return page.has_next();
		});
	}
	else if (item->text(0) == followedArtists)
	{
		spotify.followed_artists([item](const Result<lib::spt::page<lib::spt::artist>> &result)
		{
			if (!result.success())
			{
				StatusMessage::error(QStringLiteral("Failed to get artists: %1")
					.arg(result.message()));

				return false;
			}

			const auto &page = result.value();
			std::vector<ListItem::Library> results;
			results.reserve(page.items.size());

			for (const auto &artist: page.items)
			{
				results.emplace_back(artist);
			}

			itemsLoaded(results, item);
			return page.has_next();
		});
	}
}

void List::Library::itemsLoaded(std::vector<ListItem::Library> &items, QTreeWidgetItem *item)
{
	// No results
	if (items.empty())
	{
		auto *child = new QTreeWidgetItem(item, {
			"No results"
		});
		child->setDisabled(true);
		child->setToolTip(0, "If they should be here, try logging out and back in");
		item->addChild(child);
		return;
	}

	// Add all to the list
	for (const ListItem::Library &current : items)
	{
		auto *child = new ListItem::LibraryItem(item, QString::fromStdString(current.name()));
		child->setToolTip(0, current.tooltip());

		using DataRole = ListItem::LibraryItem::DataRole;
		child->setData(0, static_cast<int>(DataRole::Entity), current.data());
		child->setData(0, static_cast<int>(DataRole::Index), item->childCount());

		if (current.data().canConvert<lib::spt::saved_album>())
		{
			const std::string &addedAtStr = current.data().value<lib::spt::saved_album>().added_at;
			const QDateTime addedAt = DateTime::parseIso(QString::fromStdString(addedAtStr));
			child->setData(0, static_cast<int>(DataRole::AddedAt), addedAt);
		}

		item->addChild(child);
	}

	item->sortChildren(0, Qt::AscendingOrder);
}

void List::Library::onMenuRequested(const QPoint &pos)
{
	auto *item = itemAt(pos);
	if (item == nullptr)
	{
		return;
	}

	using DataRole = ListItem::LibraryItem::DataRole;
	const QVariant data = item->data(0, static_cast<int>(DataRole::Entity));

	if (data.canConvert<lib::spt::saved_album>())
	{
		const lib::spt::album album = data.value<lib::spt::saved_album>().album;
		auto *menu = new Menu::Album(spotify, cache, album.id, this);
		menu->popup(mapToGlobal(pos));
		return;
	}

	const QString text = item->text(0);
	if (text == savedAlbums)
	{
		auto *menu = new Menu::LibraryCategory(settings.general.saved_albums_order, this);
		connect(menu, &Menu::LibraryCategory::sortOrderChanged,
			[this, item](const LibrarySortOrder sortOrder) -> void
			{
				item->setData(0, static_cast<int>(Library::DataRole::SortOrder), static_cast<int>(sortOrder));
				item->sortChildren(0, Qt::AscendingOrder);

				settings.general.saved_albums_order = sortOrder;
				settings.save();
			}
		);
		menu->popup(mapToGlobal(pos));
	}
}

void List::Library::onItemEntered(QTreeWidgetItem *item, int column)
{
	if (!item->toolTip(0).isEmpty() || column != 0 || item->parent() == nullptr)
	{
		return;
	}

	using DataRole = ListItem::LibraryItem::DataRole;
	const QVariant data = item->data(0, static_cast<int>(DataRole::Entity));

	if (!data.canConvert<lib::spt::saved_album>())
	{
		return;
	}

	const lib::spt::album album = data.value<lib::spt::saved_album>().album;
	tooltip.set(item, album);
}
