#pragma once
#include <ArduinoJson.h>
#include <PersistableStore.h>

#include <string>
#include <vector>

#include "RecentBooksStore.h"

// Books that the reader starred to read later, latest first.
class StarredBooksStore : public PersistableStore<StarredBooksStore> {
 public:
  static constexpr size_t MAX_BOOKS = 200;

  static const char* getFilePath() { return "/.crosspoint/starred.json"; }
  void toJson(JsonDocument& doc) const;
  bool fromJson(JsonVariantConst doc);

  const std::vector<RecentBook>& getBooks() const { return books; }
  bool contains(const std::string& path) const;
  // Saves the change. False if the list is full or cannot be saved.
  bool add(const std::string& path, const std::string& title, const std::string& author);
  bool remove(const std::string& path);
  void updatePath(const std::string& oldPath, const std::string& newPath);
  // Drops books that are no longer on the SD card.
  void pruneMissing();

 private:
  std::vector<RecentBook> books;

  StarredBooksStore() = default;
  ~StarredBooksStore() = default;
  friend class PersistableStore<StarredBooksStore>;
};

#define STARRED_BOOKS StarredBooksStore::getInstance()
