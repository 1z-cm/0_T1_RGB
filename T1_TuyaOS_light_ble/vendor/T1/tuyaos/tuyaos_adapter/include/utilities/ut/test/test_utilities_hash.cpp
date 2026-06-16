#include <string.h>
#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "mockcpp/mockcpp.hpp"

#include "tuya_hashmap.h"
#include "tkl_memory.h"

TEST(UT, init)
{
    int ans = 1;

    ASSERT_EQ(ans, 1);
    GlobalMockObject::verify();
}

TEST(hashmap, new_with_0_size)
{
    MAP_T ans = tuya_hashmap_new(0);

    ASSERT_EQ(ans, nullptr);
}

TEST(hashmap, normal)
{
    //new
    MAP_T has = tuya_hashmap_new(1);
    ASSERT_NE(has, nullptr);

    //length=0
    INT_T len = tuya_hashmap_length(has);
    ASSERT_EQ(len, 0);

    //put
    CONST CHAR_T* key = "hello";
    CONST CHAR_T* value = "world";
    INT_T ans = tuya_hashmap_put(has, key, (CONST ANY_T)value);
    ASSERT_EQ(ans, MAP_OK);

    //get
    CHAR_T* value_out = nullptr;
    ans = tuya_hashmap_get(has, key, (ANY_T *)&value_out);
    ASSERT_EQ(ans, MAP_OK);
    ASSERT_STREQ(value, value_out);
    ASSERT_EQ(value, value_out);

    // //get error key
    // CONST CHAR_T* err_key = "hel";
    // ans = tuya_hashmap_get(has, err_key, (ANY_T *)&value_out);
    // ASSERT_EQ(ans, MAP_MISSING);
    // ASSERT_EQ(value_out, nullptr);

    // // remove error key
    // ans =  tuya_hashmap_remove(has, (CHAR_T *)err_key, NULL);
    // ASSERT_EQ(ans, MAP_OK);

    // remove
    ans =  tuya_hashmap_remove(has, (CHAR_T *)key, NULL);
    ASSERT_EQ(ans, MAP_OK);

    //remove repeat
    ans =  tuya_hashmap_remove(has, (CHAR_T *)key, NULL);
    ASSERT_EQ(ans, MAP_MISSING);

    //length=0
    len = tuya_hashmap_length(has);
    ASSERT_EQ(len, 0);

    tuya_hashmap_free(has);
}

TEST(hashmap, put_over_siz)
{
    //new
    MAP_T has = tuya_hashmap_new(1);
    ASSERT_NE(has, nullptr);

    //put
    CONST CHAR_T* key = "hello";
    CONST CHAR_T* value = "world";
    INT_T ans = tuya_hashmap_put(has, key, (CONST ANY_T)value);
    ASSERT_EQ(ans, MAP_OK);

    //put over size
    CONST CHAR_T* key_2 = "good";
    CONST CHAR_T* value_2 = "bye";
    ans = tuya_hashmap_put(has, key_2, (CONST ANY_T)value_2);
    ASSERT_EQ(ans, MAP_OK); //这条case应该时有问题的

    //length=1
    INT_T len = tuya_hashmap_length(has);
    ASSERT_EQ(len, 2);

    tuya_hashmap_free(has);
}

TEST(hashmap, new_malloc_error)
{
    //mock
    void *mock_ans = nullptr;
    MOCKER(tkl_system_malloc)
        .expects(exactly(1))
        .will(returnValue(mock_ans));

    //new
    MAP_T has = tuya_hashmap_new(1);
    ASSERT_EQ(has, nullptr);

    GlobalMockObject::verify();
}

