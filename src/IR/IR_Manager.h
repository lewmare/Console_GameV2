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
#include <Preferences.h>
#include <memory>

// ===== Storage limits =====
#define IR_MAX_SIGNALS 5
#define IR_MAX_RAW_LEN 200
#define IR_TEST_SLOT IR_MAX_SIGNALS
#define IR_SEND_SLOT_COUNT (IR_MAX_SIGNALS + 1)
#define IR_PROFILE_NAME_LENGTH 16
#define IR_PROFILE_STORE_MAGIC 0x49525031UL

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

struct IRProfileStore
{
    uint32_t magic = IR_PROFILE_STORE_MAGIC;
    IRSignalData signals[IR_MAX_SIGNALS] = {};
    char names[IR_MAX_SIGNALS][IR_PROFILE_NAME_LENGTH] = {};
};

enum IRCaptureResult
{
    IR_RESULT_NONE,      // Tidak ada sinyal baru
    IR_RESULT_OK,        // Sinyal berhasil direkam
    IR_RESULT_DUPLICATE, // Duplikat, diabaikan
    IR_RESULT_REPEAT,    // Repeat flag, diabaikan
    IR_RESULT_SAVE_FAILED,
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
        _loadProfiles();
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
            res = _persistProfiles() ? IR_RESULT_OK : IR_RESULT_SAVE_FAILED;
            Serial.printf("[IR] Captured slot#%d — %s\n", slot + 1, describeSelected().c_str());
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
            Serial.printf("[IR] Sent slot#%d — %s\n", _selectedIdx + 1, describeSelected().c_str());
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

    bool isSending() const
    {
        return _sendActive;
    }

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
        Serial.printf("[IR] Slot → #%d (%s)\n", _selectedIdx + 1,
                      _signals[_selectedIdx].valid ? "isi" : "kosong");
    }

    void prevSlot()
    {
        _selectedIdx = (_selectedIdx - 1 + IR_MAX_SIGNALS) % IR_MAX_SIGNALS;
        Serial.printf("[IR] Slot → #%d (%s)\n", _selectedIdx + 1,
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
        snprintf(b, sizeof(b), "%s %dbit", typeToString(s.protocol, false).c_str(), s.bits);
        return String(b);
    }

    // ── Getters ───────────────────────────────────────────────
    bool hasSignal() const
    {
        return _count > 0;
    }
    int getCount() const
    {
        return _count;
    }
    int getSelectedIdx() const
    {
        return _selectedIdx;
    }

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
        snprintf(b, sizeof(b), "%s %dbit", typeToString(s.protocol, false).c_str(), s.bits);
        return String(b);
    }

    // "2/5"
    String slotLabel() const
    {
        if (_selectedIdx == IR_TEST_SLOT)
            return "TX Test";
        return String(_profileNames[_selectedIdx]);
    }

    const char *profileName(int idx) const
    {
        return idx >= 0 && idx < IR_MAX_SIGNALS ? _profileNames[idx] : "";
    }

    bool setProfileName(int idx, const char *name)
    {
        if (idx < 0 || idx >= IR_MAX_SIGNALS || name == nullptr)
            return false;

        char previousName[IR_PROFILE_NAME_LENGTH];
        strlcpy(previousName, _profileNames[idx], sizeof(previousName));
        strlcpy(_profileNames[idx], name, sizeof(_profileNames[idx]));
        if (_persistProfiles())
            return true;

        strlcpy(_profileNames[idx], previousName, sizeof(_profileNames[idx]));
        return false;
    }

    bool clearProfiles()
    {
        IRProfileStore clearedProfiles;
        for (int i = 0; i < IR_MAX_SIGNALS; ++i)
            snprintf(clearedProfiles.names[i], sizeof(clearedProfiles.names[i]), "Remote %d",
                     i + 1);

        if (!_persistProfileStore(clearedProfiles))
            return false;

        memcpy(_signals, clearedProfiles.signals, sizeof(_signals));
        memcpy(_profileNames, clearedProfiles.names, sizeof(_profileNames));
        _count = 0;
        _selectedIdx = 0;
        return true;
    }

  private:
    std::unique_ptr<IRrecv> _irrecv;
    std::unique_ptr<IRsend> _irsend;
    decode_results _results;

    IRSignalData _signals[IR_MAX_SIGNALS] = {};
    char _profileNames[IR_MAX_SIGNALS][IR_PROFILE_NAME_LENGTH] = {};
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

    void _setDefaultProfileNames()
    {
        for (int i = 0; i < IR_MAX_SIGNALS; ++i)
            snprintf(_profileNames[i], sizeof(_profileNames[i]), "Remote %d", i + 1);
    }

    void _loadProfiles()
    {
        _setDefaultProfileNames();

        Preferences preferences;
        if (!preferences.begin("irprofiles", true))
        {
            Serial.println("[IR] Could not open profile storage");
            return;
        }

        const size_t storedSize = preferences.getBytesLength("profiles");
        if (storedSize == 0)
        {
            preferences.end();
            return;
        }

        IRProfileStore stored;
        const size_t readSize = storedSize == sizeof(stored)
                                    ? preferences.getBytes("profiles", &stored, sizeof(stored))
                                    : 0;
        preferences.end();
        if (readSize != sizeof(stored) || stored.magic != IR_PROFILE_STORE_MAGIC)
        {
            Serial.println("[IR] Invalid saved profiles; using empty profiles");
            return;
        }

        memcpy(_signals, stored.signals, sizeof(_signals));
        memcpy(_profileNames, stored.names, sizeof(_profileNames));
        _count = 0;
        for (int i = 0; i < IR_MAX_SIGNALS; ++i)
        {
            _profileNames[i][IR_PROFILE_NAME_LENGTH - 1] = '\0';
            bool invalidSignal = _signals[i].rawLen > IR_MAX_RAW_LEN;
            if (_signals[i].valid)
            {
                invalidSignal |= _signals[i].isRaw
                                     ? _signals[i].rawLen == 0
                                     : _signals[i].protocol == UNKNOWN || _signals[i].bits == 0;
            }
            if (invalidSignal)
            {
                _signals[i] = {};
                Serial.printf("[IR] Invalid signal data in profile %d\n", i + 1);
            }
            for (size_t j = 0; _profileNames[i][j] != '\0'; ++j)
            {
                if (_profileNames[i][j] < 32 || _profileNames[i][j] > 126)
                {
                    snprintf(_profileNames[i], sizeof(_profileNames[i]), "Remote %d", i + 1);
                    break;
                }
            }
            if (_signals[i].valid)
                _count = i + 1;
            if (_profileNames[i][0] == '\0')
                snprintf(_profileNames[i], sizeof(_profileNames[i]), "Remote %d", i + 1);
        }
    }

    bool _persistProfileStore(const IRProfileStore &stored)
    {
        Preferences preferences;
        if (!preferences.begin("irprofiles", false))
        {
            Serial.println("[IR] Could not open profile storage");
            return false;
        }

        const size_t written = preferences.putBytes("profiles", &stored, sizeof(stored));
        preferences.end();
        if (written != sizeof(stored))
        {
            Serial.println("[IR] Failed to save profiles");
            return false;
        }
        return true;
    }

    bool _persistProfiles()
    {
        IRProfileStore stored;
        memcpy(stored.signals, _signals, sizeof(_signals));
        memcpy(stored.names, _profileNames, sizeof(_profileNames));
        return _persistProfileStore(stored);
    }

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