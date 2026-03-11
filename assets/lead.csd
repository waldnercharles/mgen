<CsoundSynthesizer>

<CsOptions>
; No audio driver — we pull spout manually in engine_csound_render()
--nosound
-d
--nodisplays
</CsOptions>

<CsInstruments>

sr     = 44100
ksmps  = 64        ; must match BLOCK_SIZE / 8  (512 / 8 = 64)
nchnls = 2
0dbfs  = 1.0

; ================================================================
;  Instr 1 — FM Lead
;
;  p4 = MIDI pitch (integer note number)
;  p5 = MIDI velocity (0-127)
;
;  Architecture: simple 2-operator FM  (carrier + modulator)
;   - Modulation index sweeps from bright (attack) to mellow (decay)
;   - Slight vibrato via slow LFO on carrier frequency
;   - Stereo spread via a second carrier slightly detuned
; ================================================================

instr Lead
    iFreq   = cpsmidinn(p4)
    iAmp    = (p5 / 127.0) * 0.55
    iDur    = p3

    ; --- FM parameters ---
    iCarRatio   = 1.0
    iModRatio   = 2.005           ; just above integer for slight inharmonicity
    iIndexPeak  = 5.0             ; FM index at attack  (bright/metallic)
    iIndexSus   = 1.8             ; FM index at sustain (mellow)

    ; Index envelope: bright attack, settle to sustain
    kIndex  linseg  iIndexPeak, iDur*0.15, iIndexPeak, \
                    iDur*0.20,  iIndexSus, \
                    iDur*0.55,  iIndexSus * 0.8, \
                    iDur*0.10,  0

    ; Amplitude envelope with quick attack, gentle release
    kEnv    linsegr 0, 0.008, iAmp,      \
                    iDur * 0.5, iAmp * 0.7, \
                    iDur * 0.3, iAmp * 0.4, \
                    0.12, 0

    ; Slow vibrato LFO (kicks in after 0.06 s)
    kVibDepth   linseg  0, 0.06, 0, 0.10, 0.012
    kVib        oscil   kVibDepth * iFreq, 5.2

    ; Modulator
    aMod    oscil   kIndex * iFreq * iModRatio, iFreq * iModRatio

    ; Two slightly detuned carriers for stereo width
    aCarL   oscil   kEnv, iFreq * iCarRatio + aMod + kVib
    aCarR   oscil   kEnv, iFreq * iCarRatio * 1.002 + aMod + kVib

    outs    aCarL, aCarR
endin

</CsInstruments>

<CsScore>
; Keep Csound running indefinitely — notes are driven by real-time events
; from csoundScoreEvent() in engine_csound.c
f0 36000

</CsScore>

</CsoundSynthesizer>
