#ifndef MONOPOLY_MODEL_CARD_H
#define MONOPOLY_MODEL_CARD_H

enum CardType { NoCard = 0, ExchangeCard, RobCard, AverageCard, UpgradeCard };
constexpr int CardCount = UpgradeCard;

const char* card_get_name(CardType type);

#endif
