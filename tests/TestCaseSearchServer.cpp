#include <gtest/gtest.h>
#include "InvertedIndex.h"
#include "SearchServer.h"
#include <vector>
#include <string>
#include <cmath>

using namespace std;

void assertRelativeIndexVectorEqual(const vector<RelativeIndex>& result, const vector<RelativeIndex>& expected, float epsilon = 1e-6)
{
    ASSERT_EQ(result.size(), expected.size());
    for (size_t i = 0; i < result.size(); ++i)
    {
        ASSERT_EQ(result[i].doc_id, expected[i].doc_id);
        ASSERT_NEAR(result[i].rank, expected[i].rank, epsilon); // для сравнения с плавающей запятой
    }
}

TEST(TestCaseSearchServer, TestSimple)
{
    const vector<string> docs = {
        "milk milk milk milk water water water",
        "milk water water",
        "milk milk milk milk milk water water water water water",
        "americano cappuccino"
    };

    const vector<string> request = { "milk water", "sugar" };

    const vector<vector<RelativeIndex>> expected = {
        {
            {2, 1},
            {0, 0.7},
            {1, 0.3}
        },
        {
        }
    };

    InvertedIndex idx;
    idx.UpdateDocumentBase(docs);

    SearchServer srv(idx);
    auto result = srv.search(request);

    ASSERT_EQ(result.size(), expected.size()); // Сначала проверим размер
    for (size_t i = 0; i < result.size(); ++i)
    {
        assertRelativeIndexVectorEqual(result[i], expected[i]); // Используем наш новый вспомогательный метод
    }
}

TEST(TestCaseSearchServer, TestTop5)
{
    const vector<string> docs = {
        "london is the capital of great britain",
        "paris is the capital of france",
        "berlin is the capital of germany",
        "rome is the capital of italy",
        "madrid is the capital of spain",
        "lisboa is the capital of portugal",
        "bern is the capital of switzerland",
        "moscow is the capital of russia",
        "kiev is the capital of ukraine",
        "minsk is the capital of belarus",
        "astana is the capital of kazakhstan",
        "beijing is the capital of china",
        "tokyo is the capital of japan",
        "bangkok is the capital of thailand",
        "welcome to moscow the capital of russia the third rome",
        "amsterdam is the capital of netherlands",
        "helsinki is the capital of finland",
        "oslo is the capital of norway",
        "stockholm is the capital of sweden",
        "riga is the capital of latvia",
        "tallinn is the capital of estonia",
        "warsaw is the capital of poland"
    };

    const vector<string> request = { "is the capital of" };

    const vector<vector<RelativeIndex>> expected = 
    {
        {
            {0, 1.0f},
            {1, 1.0f},
            {2, 1.0f},
            {3, 1.0f},
            {4, 1.0f}
        }
    };

    InvertedIndex idx;
    idx.UpdateDocumentBase(docs);
    SearchServer srv(idx);
    auto result = srv.search(request);

    ASSERT_EQ(result.size(), expected.size()); // Сравниваем размер
    for (size_t i = 0; i < result.size(); ++i)
    {
        assertRelativeIndexVectorEqual(result[i], expected[i]); // Проверяем каждую группу результатов
    }
}
