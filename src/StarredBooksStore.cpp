#include "StarredBooksStore.h"

#include <algorithm>
#include <utility>

namespace {
auto findBook(const std::vector<RecentBook>& books, const std::string& path) {
  return std::find_if(books.begin(), books.end(), [&path](const RecentBook& book) { return book.path == path; });
}
}  // namespace

void StarredBooksStore::toJson(JsonDocument& doc) const {
  JsonArray array = doc["books"].to<JsonArray>();
  for (const RecentBook& book : books) {
    JsonObject entry = array.add<JsonObject>();
    entry["path"] = book.path;
    entry["title"] = book.title;
    entry["author"] = book.author;
  }
}

bool StarredBooksStore::fromJson(JsonVariantConst doc) {
  books.clear();
  for (JsonObjectConst entry : doc["books"].as<JsonArrayConst>()) {
    if (books.size() >= MAX_BOOKS) break;
    RecentBook book;
    book.path = entry["path"] | "";
    book.title = entry["title"] | "";
    book.author = entry["author"] | "";
    if (!book.path.empty() && !contains(book.path)) books.push_back(std::move(book));
  }
  return true;
}

bool StarredBooksStore::contains(const std::string& path) const { return findBook(books, path) != books.end(); }

bool StarredBooksStore::add(const std::string& path, const std::string& title, const std::string& author) {
  if (contains(path)) return true;
  if (books.size() >= MAX_BOOKS) return false;
  RecentBook book;
  book.path = path;
  book.title = title;
  book.author = author;
  books.insert(books.begin(), std::move(book));
  return saveToFile();
}

bool StarredBooksStore::remove(const std::string& path) {
  const auto book = findBook(books, path);
  if (book == books.end()) return true;
  books.erase(book);
  return saveToFile();
}

void StarredBooksStore::updatePath(const std::string& oldPath, const std::string& newPath) {
  const auto book = findBook(books, oldPath);
  if (book == books.end()) return;
  books[book - books.begin()].path = newPath;
  saveToFile();
}

void StarredBooksStore::pruneMissing() {
  const auto missing = std::remove_if(books.begin(), books.end(), &RecentBooksStore::isMissing);
  if (missing == books.end()) return;
  books.erase(missing, books.end());
  saveToFile();
}
