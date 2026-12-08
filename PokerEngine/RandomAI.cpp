#include "pch.h"
#include "RandomAI.h"

RandomAI::RandomAI() : rng(std::random_device{}()) {}

Action RandomAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions) {
	std::array<ActionType, 5> actions;
	std::size_t legalActionCount = 0;
	int amount = 0;

	if(legalActions.canFold) {
		actions[legalActionCount++] = ActionType::Fold;
	}
	if(legalActions.canCheck) {
		actions[legalActionCount++] = ActionType::Check;
	}
	if(legalActions.canCall) {
		actions[legalActionCount++] = ActionType::Call;
	}
	if(legalActions.canBet) {
		actions[legalActionCount++] = ActionType::Bet;
	}
	if(legalActions.canRaise) {
		actions[legalActionCount++] = ActionType::Raise;
	}

	if(legalActionCount == 0) {
		throw std::logic_error("No legal actions available");
	}

	std::uniform_int_distribution<std::size_t> dist(0, legalActionCount - 1);
	ActionType chosenAction = actions[dist(rng)];

	switch (chosenAction)
	{	
	case ActionType::Fold:
	case ActionType::Check:
		amount = 0;
		break;
	case ActionType::Call:
		amount = legalActions.callAmount;
		break;
	case ActionType::Bet: {
		std::uniform_int_distribution<int> betDist(legalActions.minBet, legalActions.maxBet);
		amount = betDist(rng);
		break;
	}
	case ActionType::Raise: {
		std::uniform_int_distribution<int> raiseDist(legalActions.minRaise, legalActions.maxRaise);
		amount = raiseDist(rng);
		break;
	}
	default:
		break;
	}

	return Action{ chosenAction, amount };
}