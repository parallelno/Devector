// vector06sdl (c) 2018 Viacheslav Slavinsky
// AY kernel
//
// Modified AY implementation from Emuscriptoria project
// https://sourceforge.net/projects/emuscriptoria/
#pragma once

#include <string.h>
#include <cstdint>

class SoundAY8910
{
    int ayr[16 + 3];

    int envc;
    int envv;
    int envx;
    int ay13;
    int tons;
    int noic;
    int noiv;
    int noir;
    int ayreg;

public:
    SoundAY8910() { Reset(); }
    void Reset() { Init(); }
    void Init()
    {
        memset(this->ayr, 0, sizeof(ayr));
        this->envc = 0;
        this->envv = 0;
        this->envx = 0;
        this->ay13 = 0;
        this->tons = 0;
        this->noic = 0;
        this->noiv = 0;
        this->noir = 1;
        this->ayreg = 0;
    }

    /**
     * Channel step - calculates the output for one channel
     * @param ch Channel number (0, 1, or 2)
     * @returns Channel output value (0.0 to 1.0)
     */
    float CStep(int ch)
    {
        static const float amp[] = {
            0.0f, 0.0137f, 0.0205f, 0.0291f,
            0.0423f, 0.0618f, 0.0847f, 0.1369f,
            0.1691f, 0.2647f, 0.3527f, 0.4499f,
            0.5704f, 0.6873f, 0.8482f, 1.0f
        };

        if (++this->ayr[ch + 16] >= (this->ayr[ch << 1] | this->ayr[1 | (ch << 1)] << 8)) {
            this->ayr[ch + 16] = 0;
            this->tons ^= 1 << ch;
        }

        int mode_l = this->ayr[8 + ch] & 0x10;  // channel M bit: 1 = env, 0 = ayr[8+ch] lsb
        int mixer = this->ayr[7];               // ayr[7] mixer control: x x nC nB nA tC tB tA
        int tone_ena_l = mixer >> ch;           // tone enable
        int tone_src = this->tons >> ch;        // tone source
        int noise_ena_l = mixer >> (ch + 3);    // noise enable
        int noise_gen_op = this->noiv;          // noise source
        float mix = static_cast<float>(((tone_ena_l | tone_src) & (noise_ena_l | noise_gen_op)) & 1);

        float result = mix * amp[mode_l ? this->envv : ((this->ayr[8 + ch] & 0x0f))];
        return result;
    }


   /**
    * Envelope step - advances the envelope generator
    * @returns Current envelope value (0-15)
    */
    int EStep()
    {
        if (this->envx >> 4) {
            if (this->ay13 & 1) // ENV.HOLD
                return 15 * (((this->ay13 >> 1) ^ this->ay13) & 2) / 2;
            this->envx = 0;
            this->ay13 ^= (this->ay13 << 1) & 4;
        }
        return this->ay13 & 4 ? this->envx++ : 15 - this->envx++;
    }

    float Clock()
    {
        if (++this->envc >= (this->ayr[11] << 1 | this->ayr[12] << 9)) {
            this->envc = 0;
            this->envv = this->EStep();
        }

        if (++this->noic >= this->ayr[6] << 1) {
            this->noic = 0;
            this->noiv = this->noir & 1;
            this->noir = (this->noir ^ (this->noiv * 0x24000)) >> 1;
        }
        return (this->CStep(0) + this->CStep(1) +
            this->CStep(2) ) / 3.0f;
    }

   /**
    * Mute operation - advances counters without producing output
    */
    void Mute()
    {
        if (++this->envc >= (this->ayr[11] << 1 | this->ayr[12] << 9)) {
            this->envc = 0;
            if (this->envx >> 4 && ~this->ay13 & 1) {
                this->envx = 0;
                this->ay13 ^= this->ay13 << 1 & 4;
            }
        }
        if (++this->noic >= this->ayr[6] << 1) {
            this->noic = 0;
            this->noiv = this->noir & 1;
            this->noir = (this->noir ^ this->noiv * 0x24000) >> 1;
        }
        if (++this->ayr[16] >= (this->ayr[0] | this->ayr[1] << 8)) {
            this->ayr[16] = 0;
            this->tons ^= 1;
        }
        if (++this->ayr[17] >= (this->ayr[2] | this->ayr[3] << 8)) {
            this->ayr[17] = 0;
            this->tons ^= 2;
        }
        if (++this->ayr[18] >= (this->ayr[4] | this->ayr[5] << 8)) {
            this->ayr[18] = 0;
            this->tons ^= 4;
        }
    }

    void Write(int addr, int val)
    {
        static const uint8_t rmask[] = {
            0xff, 0x0f, 0xff, 0x0f,
            0xff, 0x0f, 0x1f, 0xff,
            0x1f, 0x1f, 0x1f, 0xff,
            0xff, 0x0f, 0xff, 0xff
        };

        if (addr == 1) {
            this->ayreg = val & 0x0f;
        }
        else {
            this->ayr[this->ayreg] = val & rmask[this->ayreg];
            if (this->ayreg == 13) {
                this->envx = 0;
                this->ay13 = ((val & 0xc) == 0x00) ? 9 : ((val & 0xc) == 4) ? 15 : val;
            }
            // CONT|ATT|ALT|HOLD: 00xx => 1001, 01xx => 1111
        }
    }

    int Read(int addr)
    {
        if (addr == 1) {
            return this->ayreg;
        }
        return this->ayr[this->ayreg];
    }
};


class TurboSound
{
    SoundAY8910 chips[2];
    int selected = 0;

public:
    void Reset()
    {
        for (auto& chip : chips) chip.Reset();
        selected = 0;
    }

    void Write(int addr, int val)
    {
        if (addr == 1 && (val == 0xfe || val == 0xff)) {
            selected = val & 1;
            return;
        }
        chips[selected].Write(addr, val);
    }

    int Read(int addr) { return chips[selected].Read(addr); }

    float Clock() { return chips[0].Clock() + chips[1].Clock(); }
};


class AYWrapper
{
private:
    TurboSound& ay;
    float last;
    int ayAccu;

public:
    AYWrapper(TurboSound& _ay) : ay(_ay)
    {
        Init();
    }

    void Reset()
    {
        ay.Reset();
        Init();
    }

    void Init()
    {
        ayAccu = 0;
        last = 0.0;
    }

    float Clock(int _cycles)
    {
        this->ayAccu += 7 * _cycles;
        float aysamp = 0;
        int avg = 0;
        for (; this->ayAccu >= 96; this->ayAccu -= 96) {
            aysamp += this->ay.Clock();
            ++avg;
        }
        this->last = avg > 0 ? aysamp / avg : this->last;
        return this->last;
    }
};
