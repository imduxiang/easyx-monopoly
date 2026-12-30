#include "model/card.h"

const char* card_get_name(CardType type) {
    switch (type) {
    case ExchangeCard: return "Exchange Card";
    case RobCard: return "Rob Card";
    case AverageCard: return "Average Card";
    case UpgradeCard: return "Upgrade Card";
    case NoCard: return "";
    }
    return "";
}
