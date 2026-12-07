//
//  gameLoading.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/6/26.
//

#pragma once

#include <string>
#include <vector>

struct Game{
    std::string name;
    std::string filepath;
};

class gameLibrary{
private:
    std::vector<Game> games;
    

public:
    static constexpr std::size_t kVisibleRows = 7;

    float scrollOffset = 0.f;
    float panelHeight = 700.0f;
    float rowHeight = panelHeight / static_cast<float>(kVisibleRows);
    
    void loadLibrary();
    
    Game getGameData(std::size_t index) const;
    
    void printData();
    
    std::size_t size() const{
        return games.size();
    }
};
