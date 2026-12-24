#include "SpaceCab.h"
#include "sounds/Sounds.h"

// Effects if the setting is Both or SFX, the theme if it is Both or Music.

void Game::playSoundEffect(SoundEffect effect, uint8_t semitones) {

    if (this->cookie->data.sound == SoundSetting::Both || this->cookie->data.sound == SoundSetting::SFX) {
        audio::sfx(static_cast<uint8_t>(effect), semitones);
    }

}

void Game::playNote(uint16_t hz, uint16_t ms, bool soft) {

    if (this->cookie->data.sound == SoundSetting::Both || this->cookie->data.sound == SoundSetting::SFX) {
        audio::blip(hz, ms, soft);
    }

}

void Game::playTheme() {

    if (this->cookie->data.sound == SoundSetting::Both || this->cookie->data.sound == SoundSetting::Music) {
        audio::melody(Sounds::THEME);
    }

}

void Game::nextSoundSetting() {

    this->cookie->data.sound = static_cast<SoundSetting>((static_cast<uint8_t>(this->cookie->data.sound) + 1) % static_cast<uint8_t>(SoundSetting::Count));
    this->cookie->save();
    this->gamePlayVariables.soundCounter = SOUND_COUNTER_MAX;

    audio::setOn(this->cookie->data.sound != SoundSetting::None);
    audio::stopMusic();
    this->playTheme();
    this->playSoundEffect(SoundEffect::Kaching);

}
