#pragma once

#include "../platform/Platform.h"
#include "../utils/Constants.h"
#include "../utils/Enums.h"
#include "Card.h"

struct Bid {

    private:
    
        Suit suit = Suit::None;       
        uint8_t level = 0;                              // e.g., 6 for "6 Spades", 8 for "8 No Trumps"
        uint8_t playerIdx = 0;
        BidType type = BidType::None;
        uint16_t bidScore = 0;                          // The internal evaluation score for the hand

    public:

        Suit getSuit() const                                  { return this->suit; }
        BidType getBidType() const                            { return this->type; }
        uint8_t getLevel() const                              { return this->level; }
        uint8_t getPlayerIdx() const                          { return this->playerIdx; }
        uint16_t getBidScore() const                          { return this->bidScore; }

        void setSuit(Suit val)                          { this->suit = val; }
        void setBidType(BidType val)                    { this->type = val; }
        void setLevel(uint8_t val)                      { this->level = val; }
        void setBidScore(uint16_t val)                  { this->bidScore = val; }
        void setPlayerIdx(uint16_t val)                 { this->playerIdx = val; }

        void reset(uint8_t playerIdx) {
        
            this->playerIdx = playerIdx;
            this->type = BidType::None;
            this->suit = Suit::None;
            this->level = 0;
            this->bidScore = 0;
            
        }
              
        uint16_t getScore() const {

            switch (this->getBidType()) {
            
                case BidType::No_Trumps:
                    return (((this->getLevel() - 6) * 100) + 120);

                case BidType::Suit:
                    {
                        uint16_t base = ((this->getLevel() - 6) * 100);

                        switch (this->getSuit()) {
                        
                            case Suit::Spades:
                                return base + 40;
                        
                            case Suit::Clubs:
                                return base + 60;
                        
                            case Suit::Diamonds:
                                return base + 80;
                        
                            case Suit::Hearts:
                                return base + 100;

                        }

                    }

                    break;

                case BidType::Misere:
                    return 250;

                #ifdef OPEN_MISERE
                    case BidType::Open_Misere:
                        return 500;
                #endif

                default:
                    return 0;

            }
            
        }


        bool isHigherThan(const Bid& other) const {

            if (other.type == BidType::Misere && this->level >= 8) return true;
            
            return this->getScore() > other.getScore();

        }


        uint8_t getImageIndex() {
        
            switch (this->getBidType()) {

                case BidType::Suit:
                    return (static_cast<uint8_t>(this->suit) * 5) + (this->level - 6);

                case BidType::No_Trumps:
                    return 20 + (this->level - 6);

                case BidType::Pass:
                    return 25;

                case BidType::Misere:
                    return 26;

                default:                        // CHGame: no bid yet (the Arduboy returned whatever was left in a register)
                    return 25;

            }

        }

        void setBid(Bid &bid) {
        
            this->setBidScore(bid.getBidScore());
            this->setBidType(bid.getBidType());
            this->setLevel(bid.getLevel());
            this->setSuit(bid.getSuit());
            
        }

};