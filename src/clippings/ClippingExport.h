#pragma once

#include <cstddef>
#include <set>
#include <string>

class ClippingStore;

// Writes the clippings of a book as a Markdown file, for reading outside the device.
namespace clippingExport {

inline constexpr char EXPORT_DIR[] = "/Clippings";

// Path for a book's file. Adds a number if another book in this export already has the name.
std::string pathForBook(const std::string& title, const std::string& author, std::set<std::string>& usedPaths);

// Replaces the file at path with the clippings of the loaded book, in reading order.
// An existing file stays as it is if the export fails.
bool writeBook(const ClippingStore& store, const std::string& path);

}  // namespace clippingExport
