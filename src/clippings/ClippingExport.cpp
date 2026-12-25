#include "ClippingExport.h"

#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <numeric>
#include <tuple>
#include <vector>

#include "ClippingStore.h"
#include "util/StringUtils.h"

namespace {
constexpr size_t MAX_NAME_BYTES = 100;

bool writeText(HalFile& file, const std::string& text) { return file.write(text.data(), text.size()) == text.size(); }

// Prefixes every line, so that a passage with several paragraphs stays one quote.
std::string quote(const std::string& text) {
  std::string out = "> ";
  out.reserve(text.size() + 16);
  for (const char c : text) {
    if (c == '\r') continue;
    out += c;
    if (c == '\n') out += "> ";
  }
  return out;
}

std::string formatDate(const uint32_t timestamp) {
  if (timestamp == 0) return {};
  const time_t time = static_cast<time_t>(timestamp);
  struct tm local;
  if (!localtime_r(&time, &local)) return {};
  char date[16];
  return strftime(date, sizeof(date), "%Y-%m-%d", &local) > 0 ? date : "";
}

std::vector<size_t> readingOrder(const ClippingStore& store) {
  std::vector<size_t> order(store.clippingCount());
  std::iota(order.begin(), order.end(), 0);
  const auto position = [&store](const size_t index) {
    const Clipping& clipping = *store.clippingAt(index);
    return std::make_tuple(clipping.spineIndex, clipping.startPage, clipping.startWordIndex);
  };
  std::stable_sort(order.begin(), order.end(), [&store, &position](const size_t a, const size_t b) {
    const Clipping& first = *store.clippingAt(a);
    const Clipping& second = *store.clippingAt(b);
    // Page numbers change with the font size; text offsets do not.
    if (first.spineIndex == second.spineIndex && first.startOffset != UINT32_MAX && second.startOffset != UINT32_MAX) {
      return first.startOffset < second.startOffset;
    }
    return position(a) < position(b);
  });
  return order;
}

bool writeClippings(const ClippingStore& store, HalFile& file) {
  std::string heading = "# " + store.getBookTitle() + "\n";
  if (!store.getBookAuthor().empty()) heading += "\n" + store.getBookAuthor() + "\n";
  if (!writeText(file, heading)) return false;

  std::string chapter;
  for (const size_t index : readingOrder(store)) {
    const Clipping& clipping = *store.clippingAt(index);
    std::string text;
    if (!store.readClippingText(index, text)) return false;

    std::string block;
    if (clipping.chapterTitle[0] != '\0' && chapter != clipping.chapterTitle) {
      chapter = clipping.chapterTitle;
      block += "\n## " + chapter + "\n";
    }
    block += "\n" + quote(text) + "\n";
    if (clipping.noteLength > 0) {
      std::string note;
      if (!store.readClippingNote(index, note)) return false;
      block += "\n**Note:** " + note + "\n";
    }
    const std::string date = formatDate(clipping.timestamp);
    if (!date.empty()) block += "\n*" + date + "*\n";
    if (!writeText(file, block)) return false;
  }
  return true;
}
}  // namespace

std::string clippingExport::pathForBook(const std::string& title, const std::string& author,
                                        std::set<std::string>& usedPaths) {
  const std::string name =
      StringUtils::sanitizeFilename(author.empty() ? title : title + " - " + author, MAX_NAME_BYTES);
  const std::string base = std::string(EXPORT_DIR) + "/" + name;
  std::string path = base + ".md";
  for (int number = 2; !usedPaths.insert(path).second; ++number) {
    path = base + " (" + std::to_string(number) + ").md";
  }
  return path;
}

bool clippingExport::writeBook(const ClippingStore& store, const std::string& path) {
  Storage.mkdir(EXPORT_DIR);
  const std::string temporaryPath = path + ".tmp";
  HalFile file;
  if (!Storage.openFileForWrite("CLIPX", temporaryPath, file)) {
    LOG_ERR("CLIPX", "Failed to open %s", temporaryPath.c_str());
    return false;
  }
  const bool written = writeClippings(store, file);
  const bool closed = file.close();
  if (written && closed) {
    if (Storage.exists(path.c_str())) Storage.remove(path.c_str());
    if (Storage.rename(temporaryPath.c_str(), path.c_str())) return true;
  }
  LOG_ERR("CLIPX", "Failed to export %s", path.c_str());
  Storage.remove(temporaryPath.c_str());
  return false;
}
