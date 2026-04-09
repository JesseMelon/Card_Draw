#include <stdio.h>
#include <stdint.h>

//
#define SYS_EVAL()                                                             \
	do {                                                                   \
		if (__builtin_cpu_supports("bmi2")) {                          \
			printf("BMI2 supported");                              \
		}                                                              \
	} while (0);

struct deck {
	uint64_t freelist;
	uint8_t remaining;
};

void deck_init(struct deck* deck)
{
	// declare 52 cards as free
	deck->freelist = 0x000FFFFFFFFFFFFFULL; //((1LU << 52LU) - 1U);
	deck->remaining = 52;
}

/**
 * @brief Draws a card randomly using hardware instructions or branchless binary
 * search
 *
 * @param[in] deck ptr to initialized deck struct
 * @param[in] rand a random seed to determine card
 * @return int 0-52 for which card drawn
 */
int draw(struct deck* deck, uint64_t rand);

// #define BMI2
#ifdef BMI2
#include <immintrin.h>
int draw(struct deck* deck, uint64_t rand)
{
	if (deck->remaining == 0) return -1; // Idiot guard can be removed

	// bound with negligible bias
	rand = rand * deck->remaining >> 16U;

	// PDEP finds the absolute bit position of the n-th '1'
	uint64_t res = _pdep_u64(1ULL << n, deck->freelist);
	int pos = __builtin_ctzll(res); // Get the bit index

	// Update deck state
	deck->freelist &= ~(1ULL << pos);
	deck->remaining--;

	return pos;
}
#else
int draw(struct deck* deck, uint64_t rand)
{
	if (deck->remaining == 0) return -1; // Idiot guard can be removed

	uint64_t freelist = deck->freelist;
	uint8_t pos = 0;
	uint64_t count;
	int absent;

	// bound with negligible bias
	rand = rand * deck->remaining >> 16U;

	count = (uint64_t)__builtin_popcountll(freelist & 0xFFFFFFFFULL);
	absent = (rand >= count);
	rand -= absent ? count : 0;
	pos += absent ? 32 : 0;
	freelist >>= absent ? 32U : 0;

	count = (uint64_t)__builtin_popcountll(freelist & 0xFFFFULL);
	absent = (rand >= count);
	rand -= absent ? count : 0;
	pos += absent ? 16 : 0;
	freelist >>= absent ? 16U : 0;

	count = (uint64_t)__builtin_popcountll(freelist & 0xFFULL);
	absent = (rand >= count);
	rand -= absent ? count : 0;
	pos += absent ? 8 : 0;
	freelist >>= absent ? 8U : 0;

	count = (uint64_t)__builtin_popcountll(freelist & 0xFULL);
	absent = (rand >= count);
	rand -= absent ? count : 0;
	pos += absent ? 4 : 0;
	freelist >>= absent ? 4U : 0;

	count = (uint64_t)__builtin_popcountll(freelist & 0x3ULL);
	absent = (rand >= count);
	rand -= absent ? count : 0;
	pos += absent ? 2 : 0;
	freelist >>= absent ? 2U : 0;

	count = (uint64_t)__builtin_popcountll(freelist & 0x1ULL);
	absent = (rand >= count);
	pos += absent ? 1U : 0;

	deck->freelist &= ~(1ULL << pos);
	deck->remaining--;

	return (int)pos;
}
#endif

int main()
{
	SYS_EVAL();
	struct deck deck;

	// TODO: test
	return 0;
}

/*==============================================================================
	Solid software impl of popcnt
------------------------------------------------------------------------------*/
// int popcount(uint32_t n) {
//     // Line 1: Count bits in each 2-bit group (SWAR)
//     // 0x55555555 is 01010101... in binary.
//     // The formula n - ((n >> 1) & 0x55555555) converts
//     // binary 00->00, 01->01, 10->01, 11->10 (counts of bits).
//     n = n - ((n >> 1) & 0x55555555);
//
//     // Line 2: Sum 2-bit groups into 4-bit groups
//     // 0x33333333 is 00110011... in binary.
//     // This adds the count from the left 2 bits to the right 2 bits within
//     every nibble. n = (n & 0x33333333) + ((n >> 2) & 0x33333333);
//
//     // Line 3: Sum 4-bit groups into 8-bit groups (bytes)
//     // 0x0F0F0F0F is 00001111... in binary.
//     // After the addition, the mask clears the high nibble of each byte
//     // to prevent carries from interfering with the next step.
//     n = (n + (n >> 4)) & 0x0F0F0F0F;
//
//     // Line 4: Sum all byte counts into the lowest 8 bits
//     // (n * 0x01010101) is a common trick to sum all bytes into the top byte.
//     // Then we shift right by 24 to bring that sum to the bottom.
//     n = (n * 0x01010101) >> 24;
//
//     return (int)n;
// }
