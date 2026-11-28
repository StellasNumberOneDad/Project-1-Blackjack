/*
 * File:   HumanPlayer.h
 * Purpose: A Player whose decisions come from validated console input.
 */
#ifndef HUMANPLAYER_H
#define HUMANPLAYER_H

#include "Player.h"

class HumanPlayer : public Player {
public:
    HumanPlayer(const std::string& name, int chips);

    std::string kind() const override;
    bool   isHuman() const override;
    int    chooseBet(const TableView& v) override;
    Action chooseAction(const Hand& h, const TableView& v,
                        const std::set<Action>& legal) override;
    bool   chooseInsurance(const Hand& h, const TableView& v) override;

private:
    void showHint(const Hand& h, const TableView& v,
                  const std::set<Action>& legal) const;
};

#endif /* HUMANPLAYER_H */