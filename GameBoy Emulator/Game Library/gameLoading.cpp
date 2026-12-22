//
//  gameLoading.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/6/26.
//

#include "gameLoading.hpp"
#include "../Cartridge/CartridgeFunctions.hpp"
#include "../Cartridge/Cartridge.hpp"

#include <filesystem>
#include <iostream>
#include <algorithm>

//namespace fs = std::filesystem;

void gameLibrary::loadLibrary(){
    games.clear();
    
    std::string folder = "games";
    
    for(const auto& entry : std::filesystem::directory_iterator(folder)){
        const std::string extension = entry.path().extension().string();
        if(entry.is_regular_file() && (extension == ".gb" || extension == ".gbc")){
            Game game;
            const std::string path = entry.path().string();
            std::string gameTitle = std::filesystem::path(path).stem().string();
            std::size_t detailPos = gameTitle.find('(');
            if(detailPos != std::string::npos){
                gameTitle.erase(detailPos);
            }
            
            game.name = gameTitle;
            game.filepath = path;
            
            games.push_back(game);
        }
    }
    
    std::sort(games.begin(), games.end(), [](const Game& a, const Game& b){
        return a.name < b.name;
    });
}


Game gameLibrary::getGameData(std::size_t index) const{
    if(index < games.size()){
        return games[index];
    }
    throw;
}

void gameLibrary::printData(){
    for(std::size_t i = 0; i < games.size(); ++i){
        std::cout << games[i].name << ", " << games[i].filepath << '\n';
    }
}
