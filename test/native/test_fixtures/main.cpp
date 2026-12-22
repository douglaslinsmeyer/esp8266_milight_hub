#include <unity.h>
#include <LightHubRegistry.h>

using namespace LightHub;

void test_allocator_one_device_id_per_fixture() {
  Registry r;
  Fixture* f1; Fixture* f2;
  TEST_ASSERT_EQUAL(Result::OK, r.createFixture("gazebo_post_1", Kind::RGB_CCT, &f1));
  TEST_ASSERT_EQUAL(Result::OK, r.createFixture("gazebo_post_2", Kind::RGB_CCT, &f2));
  TEST_ASSERT_EQUAL_HEX16(0x2000, f1->deviceId);
  TEST_ASSERT_EQUAL_HEX16(0x2001, f2->deviceId);  // own ID each — the 8 slots are not packed
  TEST_ASSERT_EQUAL(1, f1->id);
  TEST_ASSERT_EQUAL(2, f2->id);
  TEST_ASSERT_EQUAL(1, f1->group);
  TEST_ASSERT_EQUAL(FixtureStatus::UNPAIRED, f1->status);
}

void test_rgb_fixture_uses_group_zero() {
  Registry r;
  Fixture* f;
  TEST_ASSERT_EQUAL(Result::OK, r.createFixture("strip_1", Kind::RGB, &f));
  TEST_ASSERT_EQUAL(0, f->group);
}

void test_create_fixture_validation() {
  Registry r;
  TEST_ASSERT_EQUAL(Result::OK, r.createFixture("post_1", Kind::RGB_CCT));
  TEST_ASSERT_EQUAL(Result::NAME_TAKEN, r.createFixture("post_1", Kind::RGBW));
  TEST_ASSERT_EQUAL(Result::INVALID_NAME, r.createFixture("Post 1", Kind::RGB_CCT));
  TEST_ASSERT_EQUAL(Result::INVALID_KIND, r.createFixture("ok_name", Kind::UNKNOWN));
}

void test_device_ids_never_reused() {
  Registry r;
  Fixture* f1;
  r.createFixture("temp_fixture", Kind::RGB_CCT, &f1);
  const uint16_t f1Id = f1->id;
  TEST_ASSERT_EQUAL(Result::OK, r.deleteFixture(f1Id));
  Fixture* f2;
  r.createFixture("next_fixture", Kind::RGB_CCT, &f2);
  TEST_ASSERT_EQUAL_HEX16(0x2001, f2->deviceId);  // 0x2000 is not handed out again
  TEST_ASSERT_EQUAL(2, f2->id);                   // fixture ids not reused either
}

void test_rename_fixture() {
  Registry r;
  Fixture* f;
  r.createFixture("old_name", Kind::RGB_CCT, &f);
  r.createFixture("taken", Kind::RGB_CCT);
  TEST_ASSERT_EQUAL(Result::NAME_TAKEN, r.renameFixture(f->id, "taken"));
  TEST_ASSERT_EQUAL(Result::INVALID_NAME, r.renameFixture(f->id, "Bad Name"));
  TEST_ASSERT_EQUAL(Result::OK, r.renameFixture(f->id, "new_name"));
  TEST_ASSERT_EQUAL_STRING("new_name", f->name);
  TEST_ASSERT_EQUAL(Result::OK, r.renameFixture(f->id, "new_name"));  // rename to self is a no-op OK
}

void test_not_found_paths() {
  Registry r;
  TEST_ASSERT_EQUAL(Result::NOT_FOUND, r.deleteFixture(99));
  TEST_ASSERT_EQUAL(Result::NOT_FOUND, r.renameFixture(99, "ok_name"));
  TEST_ASSERT_NULL(r.findFixture(99));
}

void test_fixture_name_lookup() {
  Registry r;
  r.createFixture("post_1", Kind::RGB_CCT);
  TEST_ASSERT_TRUE(r.fixtureNameInUse("post_1"));
  TEST_ASSERT_FALSE(r.fixtureNameInUse("post_2"));
}

void test_adopt_remote_zone() {
  Registry r;
  Fixture* a = nullptr;
  Fixture* b = nullptr;
  TEST_ASSERT_EQUAL(Result::OK, r.adoptFixture("patio_a", Kind::RGB_CCT, 0x13CD, 1, &a));
  TEST_ASSERT_EQUAL(Result::OK, r.adoptFixture("trees_b", Kind::RGB_CCT, 0x13CD, 8, &b));
  TEST_ASSERT_TRUE(a->external);
  TEST_ASSERT_EQUAL(FixtureStatus::PAIRED, a->status);
  TEST_ASSERT_EQUAL_HEX16(0x13CD, b->deviceId);
  TEST_ASSERT_EQUAL(8, b->group);
  // adopting must not disturb the hub's own allocator
  Fixture* own = nullptr;
  r.createFixture("own_light", Kind::RGB_CCT, &own);
  TEST_ASSERT_EQUAL_HEX16(0x2000, own->deviceId);
  TEST_ASSERT_FALSE(own->external);
}

void test_adopt_validation() {
  Registry r;
  TEST_ASSERT_EQUAL(Result::INVALID_ADDRESS, r.adoptFixture("all_zones", Kind::RGB_CCT, 0x13CD, 0));
  TEST_ASSERT_EQUAL(Result::INVALID_ADDRESS, r.adoptFixture("zone_9", Kind::RGB_CCT, 0x13CD, 9));
  TEST_ASSERT_EQUAL(Result::INVALID_ADDRESS, r.adoptFixture("hub_owned", Kind::RGB_CCT, 0x2000, 1));
  TEST_ASSERT_EQUAL(Result::INVALID_ADDRESS, r.adoptFixture("no_device", Kind::RGB_CCT, 0, 1));
  TEST_ASSERT_EQUAL(Result::INVALID_ADDRESS, r.adoptFixture("wrong_kind", Kind::RGBW, 0x13CD, 1));
  TEST_ASSERT_EQUAL(Result::INVALID_NAME, r.adoptFixture("Patio A", Kind::RGB_CCT, 0x13CD, 1));
  TEST_ASSERT_EQUAL(0, r.fixtures().size());
  TEST_ASSERT_EQUAL(Result::OK, r.adoptFixture("patio_a", Kind::RGB_CCT, 0x13CD, 1));
  TEST_ASSERT_EQUAL(Result::ALREADY_ADOPTED, r.adoptFixture("patio_a", Kind::RGB_CCT, 0x13CD, 1));
  TEST_ASSERT_EQUAL(Result::NAME_TAKEN, r.adoptFixture("patio_a", Kind::RGB_CCT, 0x13CD, 2));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_allocator_one_device_id_per_fixture);
  RUN_TEST(test_rgb_fixture_uses_group_zero);
  RUN_TEST(test_create_fixture_validation);
  RUN_TEST(test_device_ids_never_reused);
  RUN_TEST(test_rename_fixture);
  RUN_TEST(test_not_found_paths);
  RUN_TEST(test_fixture_name_lookup);
  RUN_TEST(test_adopt_remote_zone);
  RUN_TEST(test_adopt_validation);
  return UNITY_END();
}
