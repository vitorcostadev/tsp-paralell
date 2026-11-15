
#include <stdio.h>
#include <assert.h>
#include <math.h>

#include "../../headers/distance.h"

#define EPSILON 0.0001f
#define TEST_CITIES 10

static CityData *create_sample_data(void)
{
    CityData *data = create();

    if (data == NULL)
        return NULL;

    for (size_t i = 0; i < TEST_CITIES; i++)
    {
        Coordinate coord = {(float)i, (float)(i + 10)};

        if (!add(data, &coord))
        {
            destroy(data);
            return NULL;
        }
    }

    return data;
}

void test_create(void)
{
    CityData *data = create();

    assert(data != NULL);
    assert(data->capacity == INITIAL_CAPACITY);
    assert(data->coordinates != NULL);
    assert(data->distances != NULL);
    assert(data->size == 0);

    /*
    if has reached at this point, the data has been
    created and initializated ok.
    */
    destroy(data);

    printf("[PASS] create\n");
}

void test_insert(void)
{
    CityData *data = create();
    assert(data != NULL);

    Coordinate coordinate = {15.0f, 25.0f};

    bool inserted = add(data, &coordinate);

    assert(inserted);
    assert(data->size == 1);
    assert(data->coordinates[0].x == 15.0f);
    assert(data->coordinates[0].y == 25.0f);

    destroy(data);

    printf("[PASS] insert\n");
}

void test_remove(void)
{
    CityData *data = create_sample_data();
    assert(data != NULL);

    generateEuclidianDistances(data);

    size_t removed_index = 4;

    bool removed = rm(data, removed_index);

    assert(removed);
    assert(data->size == 9);

    assert(data->coordinates[4].x == 5.0f);
    assert(data->coordinates[4].y == 15.0f);

    assert(data->coordinates[8].x == 9.0f);
    assert(data->coordinates[8].y == 19.0f);

    assert(fabsf(
        data->distances[0 * data->capacity + 4] -
        5.0f * sqrtf(2.0f)
    ) < EPSILON);

    destroy(data);

    printf("[PASS] remove\n");
}

void test_euclidean_distances(void)
{
    CityData *data = create_sample_data();
    assert(data != NULL);

    bool generated = generateEuclidianDistances(data);
    assert(generated);

    for (size_t i = 0; i < data->size; i++)
    {
        for (size_t j = 0; j < data->size; j++)
        {
            float distance =
                data->distances[i * data->capacity + j];

            float symmetric_distance =
                data->distances[j * data->capacity + i];

            assert(distance >= 0.0f);

            assert(fabsf(distance - symmetric_distance) < EPSILON);

            if (i == j)
                assert(fabsf(distance) < EPSILON);
        }
    }

    assert(fabsf(
        data->distances[0 * data->capacity + 9] -
        9.0f * sqrtf(2.0f)
    ) < EPSILON);

    destroy(data);

    printf("[PASS] euclidean distances\n");
}

void test_calculate_cost(void)
{
    CityData *data = create_sample_data();
    assert(data != NULL);

    bool generated = generateEuclidianDistances(data);
    assert(generated);

    int route[] = {3, 8, 1, 6, 0, 9, 4, 2, 7, 5};

    double cost = calculateCost(data, route);

    double expected_cost = 48.0 * sqrt(2.0);

    assert(fabs(cost - expected_cost) < EPSILON);

    destroy(data);

    printf("[PASS] calculate cost\n");
}

int main(void)
{
    test_create();
    test_insert();
    test_remove();
    test_euclidean_distances();
    test_calculate_cost();

    printf("\nAll tests passed!\n");

    return 0;
}
