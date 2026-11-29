#include "pch.h"
#include "HandValue.h"

bool HandValue::operator<(const HandValue& other) const {
    if (rank != other.rank) {
        return rank < other.rank;
    }

    return tieBreakers < other.tieBreakers;
}

bool HandValue::operator>(const HandValue& other) const {
	if (rank != other.rank) {
		return rank > other.rank;
	}

	return tieBreakers > other.tieBreakers;
}

bool HandValue::operator==(const HandValue& other) const {
	return rank == other.rank && tieBreakers == other.tieBreakers;
}