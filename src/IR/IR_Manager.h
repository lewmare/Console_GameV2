// ============================================================
// IR_Manager.h — IR receive, storage, and send operations.
// UI behavior is handled by IR_Clone.h.
// Library: IRremoteESP8266 by crankyoldgit
// ============================================================

#pragma once

#include <Arduino.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>
#include <memory>

// ===== Storage limits =====
#define IR_MAX_SIGNALS 5
#define IR_MAX_RAW_LEN 200
#define IR_TEST_SLOT IR_MAX_SIGNALS
#define IR_SEND_SLOT_COUNT (IR_MAX_SIGNALS + 1)

// ============================================================
// STRUCTS & ENUMS
// ============================================================

struct IRSignalData
{
    decode_type_t protocol = UNKNOWN;
    uint64_t value = 0;
    uint16_t bits = 0;
    uint16_t rawData[IR_MAX_RAW_LEN] = {};
    uint16_t rawLen = 0;
    bool isRaw = false;
    bool valid = false;
};

enum IRCaptureResult
{
    IR_RESULT_NONE,      // Tidak ada sinyal baru
    IR_RESULT_OK,        // Sinyal berhasil direkam
    IR_RESULT_DUPLICATE, // Duplikat, diabaikan
    IR_RESULT_REPEAT,    // Repeat flag, diabaikan
};

enum IRSendResult
{
    IR_SEND_OK,
    IR_SEND_EMPTY,
    IR_SEND_PENDING,
    IR_SEND_BUSY,
};

// ============================================================
// IRManager CLASS
// ============================================================

class IRManager
{
public:
    // ── begin() ───────────────────────────────────────────────
    // Panggil di setup(). Pin dari Config.h diteruskan ke sini.
    void begin(uint8_t rxPin, uint8_t txPin, uint16_t bufSize = 1024)
    {
        cancelSend();
        _irrecv.reset(new IRrecv(rxPin, bufSize, 15, true));
        _irsend.reset(new IRsend(txPin));
#if DECODE_HASH
        // Avoid treating short noise bursts as valid UNKNOWN/RAW signals.
        _irrecv->setUnknownThreshold(MIN_UNKNOWN_RAW_LEN);
#endif
        _irrecv->enableIRIn();
        _irsend->begin();
        Serial.printf("[IR] Ready | RX:%d TX:%d\n", rxPin, txPin);
    }

    // ── update() ──────────────────────────────────────────────
    // Panggil setiap frame di loop().
    // The caller handles UI feedback using the result.
    IRCaptureResult update()
    {
        if (!_irrecv || !_irrecv->decode(&_results))
            return IR_RESULT_NONE;

        IRCaptureResult res = IR_RESULT_NONE;

        if (_results.repeat)
        {
            res = IR_RESULT_REPEAT;
        }
        else if (_results.decode_type == UNKNOWN && _results.overflow)
        {
            res = IR_RESULT_NONE;
        }
        else if ((millis() - _lastRecvMs) < DUPLICATE_WINDOW_MS)
        {
            res = IR_RESULT_DUPLICATE;
        }
        else
        {
            _lastRecvMs = millis();
            // Simpan ke slot yang sedang dipilih (bukan FIFO otomatis)
            // Sehingga user bisa pilih slot sebelum capture
            int slot = _selectedIdx;
            _store(slot, _results);
            // Update count jika slot baru
            if (slot >= _count)
                _count = slot + 1;
            res = IR_RESULT_OK;
            Serial.printf("[IR] Captured slot#%d — %s\n",
                          slot + 1, describeSelected().c_str());
        }

        _irrecv->resume();
        return res;
    }

    // Queue repeated sends; updateSend() advances one send at a time.
    // A repeat count of zero is rejected.
    IRSendResult beginSend(uint8_t repeat = 3)
    {
        if (_sendActive)
            return IR_SEND_BUSY;

        if (!_irrecv || !_irsend || repeat == 0)
            return IR_SEND_EMPTY;

        if (_selectedIdx != IR_TEST_SLOT && !_signals[_selectedIdx].valid)
            return IR_SEND_EMPTY;

        _irrecv->disableIRIn();
        _sendActive = true;
        _sendFinishing = false;
        _sendRepeat = repeat;
        _sendCount = 0;
        _nextSendAt = millis();
        return IR_SEND_PENDING;
    }

    IRSendResult updateSend()
    {
        if (!_sendActive)
            return IR_SEND_EMPTY;

        const unsigned long now = millis();
        if (static_cast<int32_t>(now - _nextSendAt) < 0)
            return IR_SEND_PENDING;

        if (_sendFinishing)
        {
            _irrecv->enableIRIn();
            _sendActive = false;
            Serial.printf("[IR] Sent slot#%d — %s\n",
                          _selectedIdx + 1, describeSelected().c_str());
            return IR_SEND_OK;
        }

        if (_selectedIdx == IR_TEST_SLOT)
        {
            _irsend->send(NEC, 0x20DF10EFUL, 32);
        }
        else
        {
            const IRSignalData &s = _signals[_selectedIdx];
            if (s.isRaw)
            {
                _irsend->sendRaw(s.rawData, s.rawLen, 38);
            }
            else
            {
                _irsend->send(s.protocol, s.value, s.bits);
            }
        }

        const unsigned long sendCompletedAt = millis();
        ++_sendCount;
        if (_sendCount == _sendRepeat)
        {
            _sendFinishing = true;
            _nextSendAt = sendCompletedAt + 100;
        }
        else
        {
            _nextSendAt = sendCompletedAt + 108;
        }
        return IR_SEND_PENDING;
    }

    bool isSending() const { return _sendActive; }

    void cancelSend()
    {
        if (!_sendActive)
            return;

        _irrecv->enableIRIn();
        _sendActive = false;
        _sendFinishing = false;
    }

    // ── Slot navigation ──────────────────────────────────────
    // Berlaku untuk mode Capture maupun Send
    void nextSlot()
    {
        _selectedIdx = (_selectedIdx + 1) % IR_MAX_SIGNALS;
        Serial.printf("[IR] Slot → #%d (%s)\n",
                      _selectedIdx + 1,
                      _signals[_selectedIdx].valid ? "isi" : "kosong");
    }

    void prevSlot()
    {
        _selectedIdx = (_selectedIdx - 1 + IR_MAX_SIGNALS) % IR_MAX_SIGNALS;
        Serial.printf("[IR] Slot → #%d (%s)\n",
                      _selectedIdx + 1,
                      _signals[_selectedIdx].valid ? "isi" : "kosong");
    }

    void nextSendSlot()
    {
        _selectedIdx = (_selectedIdx + 1) % IR_SEND_SLOT_COUNT;
        Serial.printf("[IR] Send slot → %s\n",
                      _selectedIdx == IR_TEST_SLOT ? "TX Test" : slotLabel().c_str());
    }

    void prevSendSlot()
    {
        _selectedIdx = (_selectedIdx - 1 + IR_SEND_SLOT_COUNT) % IR_SEND_SLOT_COUNT;
        Serial.printf("[IR] Send slot → %s\n",
                      _selectedIdx == IR_TEST_SLOT ? "TX Test" : slotLabel().c_str());
    }

    // Set slot langsung ke index tertentu (0-based)
    void setSlot(int idx)
    {
        if (idx >= 0 && idx < IR_MAX_SIGNALS)
        {
            _selectedIdx = idx;
            Serial.printf("[IR] Slot set → #%d\n", _selectedIdx + 1);
        }
    }

    // Cek apakah slot tertentu sudah terisi
    bool slotHasSignal(int idx) const
    {
        if (idx == IR_TEST_SLOT)
            return true;
        if (idx < 0 || idx >= IR_MAX_SIGNALS)
            return false;
        return _signals[idx].valid;
    }

    // Deskripsi slot tertentu (bukan hanya selected)
    String describeSlot(int idx) const
    {
        if (idx == IR_TEST_SLOT)
            return "NEC 32bit";
        if (idx < 0 || idx >= IR_MAX_SIGNALS)
            return "(invalid)";
        const IRSignalData &s = _signals[idx];
        if (!s.valid)
            return "(kosong)";
        if (s.isRaw)
        {
            char b[20];
            snprintf(b, sizeof(b), "RAW %d pulses", s.rawLen);
            return String(b);
        }
        char b[28];
        snprintf(b, sizeof(b), "%s %dbit",
                 typeToString(s.protocol, false).c_str(), s.bits);
        return String(b);
    }

    // ── Getters ───────────────────────────────────────────────
    bool hasSignal() const { return _count > 0; }
    int getCount() const { return _count; }
    int getSelectedIdx() const { return _selectedIdx; }

    // "SAMSUNG 32bit" atau "RAW 67pulses"
    String describeSelected() const
    {
        if (_selectedIdx == IR_TEST_SLOT)
            return "NEC 32bit";
        const IRSignalData &s = _signals[_selectedIdx];
        if (!s.valid)
            return "(empty)";
        if (s.isRaw)
        {
            char b[20];
            snprintf(b, sizeof(b), "RAW %d pulses", s.rawLen);
            return String(b);
        }
        char b[28];
        snprintf(b, sizeof(b), "%s %dbit",
                 typeToString(s.protocol, false).c_str(), s.bits);
        return String(b);
    }

    // "2/5"
    String slotLabel() const
    {
        if (_selectedIdx == IR_TEST_SLOT)
            return "TX Test";
        char b[8];
        snprintf(b, sizeof(b), "%d/%d", _selectedIdx + 1, IR_MAX_SIGNALS);
        return String(b);
    }

private:
    std::unique_ptr<IRrecv> _irrecv;
    std::unique_ptr<IRsend> _irsend;
    decode_results _results;

    IRSignalData _signals[IR_MAX_SIGNALS] = {};
    int _count = 0;
    int _selectedIdx = 0;
    unsigned long _lastRecvMs = 0;
    uint8_t _sendRepeat = 0;
    uint8_t _sendCount = 0;
    unsigned long _nextSendAt = 0;
    bool _sendActive = false;
    bool _sendFinishing = false;

    static const uint16_t DUPLICATE_WINDOW_MS = 300;
    static const uint16_t MIN_UNKNOWN_RAW_LEN = 20;

    void _store(int idx, const decode_results &r)
    {
        IRSignalData &s = _signals[idx];
        s.valid = true;
        if (r.decode_type != UNKNOWN)
        {
            s.protocol = r.decode_type;
            s.value = r.value;
            s.bits = r.bits;
            s.isRaw = false;
            s.rawLen = 0;
        }
        else
        {
            s.isRaw = true;
            s.protocol = UNKNOWN;
            s.value = 0;
            s.bits = 0;
            uint16_t len = min((uint16_t)r.rawlen, (uint16_t)IR_MAX_RAW_LEN);
            s.rawLen = len;
            for (uint16_t i = 0; i < len; i++)
                s.rawData[i] = r.rawbuf[i] * RAWTICK;
        }
    }
};