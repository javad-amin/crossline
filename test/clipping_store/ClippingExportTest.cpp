#include <ClippingExport.h>
#include <ClippingStore.h>
#include <HalStorage.h>
#include <gtest/gtest.h>

namespace {
constexpr char PATH[] = "/Clippings/Book - Author.md";

void add(ClippingStore& store, const uint16_t spine, const uint32_t offset, const char* chapter,
         const std::string& text) {
  ASSERT_EQ(store.addClipping(spine, 0, 0, 1, 0, 0, 1, chapter, 0, text, 1, offset, offset + 1),
            ClippingStore::AddResult::Added);
}

std::string contents(const std::string& path) {
  const auto file = fake::files.find(path);
  return file == fake::files.end() ? "" : std::string(file->second->bytes.begin(), file->second->bytes.end());
}

// Position of the text, which must be in the file.
size_t find(const std::string& file, const std::string& text) {
  const size_t position = file.find(text);
  EXPECT_NE(position, std::string::npos) << text << "\nnot in\n" << file;
  return position;
}

class ClippingExportTest : public ::testing::Test {
 protected:
  void SetUp() override {
    fake::reset();
    ASSERT_TRUE(store.loadForBook("/book.epub", "Book", "Author", "epub"));
  }
  ClippingStore store;
};
}  // namespace

TEST_F(ClippingExportTest, WritesChaptersInReadingOrder) {
  add(store, 2, 10, "Two", "third");
  add(store, 1, 50, "One", "second");
  add(store, 1, 5, "One", "first");
  ASSERT_TRUE(clippingExport::writeBook(store, PATH));

  const std::string file = contents(PATH);
  EXPECT_EQ(file.rfind("# Book\n\nAuthor\n", 0), 0u);
  EXPECT_LT(find(file, "## One"), find(file, "> first"));
  EXPECT_LT(find(file, "> first"), find(file, "> second"));
  EXPECT_LT(find(file, "> second"), find(file, "## Two"));
  EXPECT_LT(find(file, "## Two"), find(file, "> third"));
  EXPECT_EQ(file.find("## One", find(file, "## One") + 1), std::string::npos);
}

TEST_F(ClippingExportTest, KeepsParagraphsAndNotes) {
  add(store, 1, 5, "One", "line one\nline two");
  ASSERT_TRUE(store.setClippingNote(0, "Svenska\nفارسی"));
  ASSERT_TRUE(clippingExport::writeBook(store, PATH));

  const std::string file = contents(PATH);
  find(file, "> line one\n> line two\n");
  find(file, "**Note:** Svenska\nفارسی\n");
}

TEST_F(ClippingExportTest, FailedExportKeepsTheOldFile) {
  add(store, 1, 5, "One", "text");
  ASSERT_TRUE(clippingExport::writeBook(store, PATH));
  const std::string before = contents(PATH);

  fake::failWritePath = std::string(PATH) + ".tmp";
  EXPECT_FALSE(clippingExport::writeBook(store, PATH));
  EXPECT_EQ(contents(PATH), before);
  EXPECT_FALSE(fake::files.count(std::string(PATH) + ".tmp"));
}

TEST(ClippingExportPath, IsSafeAndUnique) {
  std::set<std::string> used;
  EXPECT_EQ(clippingExport::pathForBook("A/B: C", "", used), "/Clippings/A_B_ C.md");
  EXPECT_EQ(clippingExport::pathForBook("Same", "Me", used), "/Clippings/Same - Me.md");
  EXPECT_EQ(clippingExport::pathForBook("Same", "Me", used), "/Clippings/Same - Me (2).md");
}
