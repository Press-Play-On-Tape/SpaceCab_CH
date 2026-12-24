#pragma once

#include "../platform/CHGamePlatform.h"
#include "../entities/Level.h"
#include "Constants.h"

// The high scores, the sound setting and the player's own level. The
// Pokitto kept them in a cookie and on its SD card; on CHGame they are a
// save:: record in flash. save() only marks it changed: flush() writes it,
// between gfx_wait() and the flush (SpaceCab_CH.ino), so the game can call
// save() anywhere.

class GameCookie {

    public:

        static constexpr uint32_t Magic = save::magic("SpCb");
        static constexpr uint8_t Version = 1;

        struct Data {

            uint16_t score[5];
            char initials[5][3];
            SoundSetting sound;
            uint8_t level[LevelRecord::SAVED_SIZE];     // the player's own level; its width is 0 if there is none

        };

        Data data;

        uint16_t lastScore = 0;
        uint8_t lastScoreIndex = NO_SCORE;

    private:

        bool dirty = false;

    public:

        void load() {

            if (!save::load(Magic, Version, this->data)) {

                memset(&this->data, 0, sizeof(this->data));

                for (uint8_t x = 0; x < 5; x++) {
                    this->data.score[x] = 50 - (x * 10);
                    memset(this->data.initials[x], 'A' + x, 3);
                }

                this->save();

            }

        }

        void save()                         { this->dirty = true; }

        void flush() {

            if (this->dirty) {
                save::store(Magic, Version, this->data);
                this->dirty = false;
            }

        }

        bool hasLevel() const               { return this->data.level[LevelRecord::WIDTH] != 0; }
        void deleteLevel()                  { memset(this->data.level, 0, sizeof(this->data.level)); this->save(); }

        // Puts a score in the table, if it is good enough: lastScoreIndex says where.
        void setLastScore(uint16_t score) {

            this->lastScore = score;
            this->lastScoreIndex = NO_SCORE;

            for (uint8_t x = 0; x < 5; x++) {

                if (score >= this->data.score[x]) {

                    for (uint8_t y = 4; y > x; y--) {
                        this->data.score[y] = this->data.score[y - 1];
                        memcpy(this->data.initials[y], this->data.initials[y - 1], 3);
                    }

                    this->data.score[x] = score;
                    memset(this->data.initials[x], 'A', 3);
                    this->lastScoreIndex = x;
                    return;

                }

            }

        }

};
