#pragma once

enum struct LibrarySortOrder: unsigned char
{
	/**
	 * Default order as fetched from Spotify
	 */
	Default = 0,

	/**
	 * Alphabetical (A to Z)
	 */
	Alphabetical = 1,

	/**
	 * Recently added (most recent first)
	 */
	RecentlyAdded = 2,
};
