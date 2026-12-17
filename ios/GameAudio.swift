import AVFoundation
import Foundation

// Native audio path: no dependence on WKWebView autoplay or AudioContext state.
@MainActor
final class GameAudio {
    private var music: AVAudioPlayer?
    private var effects: [AVAudioPlayer] = []
    private var tracks: [String: Data] = [:]
    private var clips: [String: Data] = [:]
    private var mode = "off"
    private var muted = false
    private var foreground = true
    var status: [String: Any] { ["mode": mode, "playing": music?.isPlaying ?? false, "muted": muted, "foreground": foreground, "outputs": AVAudioSession.sharedInstance().currentRoute.outputs.map { $0.portType.rawValue }] }

    func prepare() {
        do {
            let session = AVAudioSession.sharedInstance()
            try session.setCategory(.playback, mode: .default, options: [.mixWithOthers])
            try session.setActive(true)
        } catch { NSLog("Spore Run audio session: %@", error.localizedDescription) }
    }

    func setForeground(_ value: Bool) {
        foreground = value
        if value { prepare(); reconcile() }
        else { music?.pause(); effects.forEach { $0.stop() }; effects.removeAll() }
    }

    func receive(_ body: [String: Any]) {
        guard let command = body["command"] as? String else { return }
        switch command {
        case "mute":
            muted = body["value"] as? Bool ?? false
            reconcile()
        case "mode":
            guard let next = body["value"] as? String,
                  ["off", "arcade", "story", "boss"].contains(next) else { return }
            if mode != next { music?.stop(); music = nil; mode = next }
            reconcile()
        case "tone":
            guard foreground, !muted else { return }
            let f = min(2400, max(40, body["frequency"] as? Double ?? 440))
            let end = min(2400, max(40, body["end"] as? Double ?? f))
            let duration = min(0.8, max(0.05, body["duration"] as? Double ?? 0.15))
            let volume = min(0.75, max(0.0, body["volume"] as? Double ?? 0.2))
            let delay = min(1.0, max(0.0, body["delay"] as? Double ?? 0.0))
            let kind = body["kind"] as? String ?? "sine"
            guard f.isFinite, end.isFinite, duration.isFinite, volume.isFinite, delay.isFinite else { return }
            playEffect(f: f, end: end, duration: duration, volume: volume, delay: delay, kind: kind)
        default: break
        }
    }

    private func reconcile() {
        if !foreground || muted || mode == "off" {
            music?.pause()
            if muted { effects.forEach { $0.stop() }; effects.removeAll() }
            return
        }
        if music?.isPlaying == true { return }
        prepare()
        if music == nil {
            do {
                if tracks[mode] == nil { tracks[mode] = Self.track(mode) }
                guard let data = tracks[mode] else { return }
                let player = try AVAudioPlayer(data: data)
                player.numberOfLoops = -1
                player.volume = 0.38
                player.prepareToPlay()
                music = player
            } catch { NSLog("Spore Run music: %@", error.localizedDescription) }
        }
        if music?.play() == false { NSLog("Spore Run music playback did not start") }
    }

    private func playEffect(f: Double, end: Double, duration: Double, volume: Double, delay: Double, kind: String) {
        effects.removeAll { !$0.isPlaying && $0.currentTime >= $0.duration - 0.01 }
        if effects.count >= 12 { effects.removeFirst().stop() }
        let key = "\(Int(f)):\(Int(end)):\(Int(duration * 100)):\(kind)"
        if clips[key] == nil {
            if clips.count >= 64 { clips.removeAll(keepingCapacity: true) }
            clips[key] = Self.wave(seconds: duration) { t in
                let phase = 2.0 * Double.pi * (f * t + (end - f) * t * t / (2.0 * duration))
                let env = min(1.0, t / 0.008) * pow(max(0.0, 1.0 - t / duration), 1.7)
                let sample = kind == "triangle" ? (sin(phase) + 0.14 * sin(3.0 * phase)) : sin(phase)
                return sample * env * 0.75
            }
        }
        do {
            guard let data = clips[key] else { return }
            let player = try AVAudioPlayer(data: data)
            player.volume = Float(volume)
            player.prepareToPlay()
            effects.append(player)
            if delay > 0 { _ = player.play(atTime: player.deviceCurrentTime + delay) }
            else { _ = player.play() }
        } catch { NSLog("Spore Run effect: %@", error.localizedDescription) }
    }

    // Original synthesized placeholder music, not a licensed or recorded soundtrack.
    private static func track(_ mode: String) -> Data {
        let beat = mode == "boss" ? 0.24 : (mode == "arcade" ? 0.28 : 0.43)
        let melody = [0, 7, 12, 7, 10, 5, 7, 3, 0, 7, 12, 15, 14, 10, 7, 3]
        let roots = [130.8128, 110.0, 116.5409, 98.0]
        let length = beat * 32.0
        return wave(seconds: length) { t in
            let k = Int(t / beat)
            let local = t.truncatingRemainder(dividingBy: beat)
            let root = roots[(k / 8) % roots.count]
            let pitch = root * 2.0 * pow(2.0, Double(melody[k % melody.count]) / 12.0)
            let env = min(1.0, local / 0.025) * max(0.0, 1.0 - local / beat)
            let p = 2.0 * Double.pi * pitch * local
            let bassLocal = t.truncatingRemainder(dividingBy: beat * 2.0)
            let bassEnv = min(1.0, bassLocal / 0.02) * max(0.0, 1.0 - bassLocal / (beat * 2.0))
            let bass = sin(2.0 * Double.pi * root * bassLocal) * bassEnv * 0.32
            let lead = (sin(p) + sin(p * 2.0) * 0.18) * env * 0.28
            let pad = sin(2.0 * Double.pi * root * 1.5 * bassLocal) * bassEnv * 0.10
            let kick = mode == "story" ? 0.0 : sin(2.0 * Double.pi * (90.0 * local - 65.0 * local * local)) * exp(-local * 26.0) * 0.27
            let fade = min(1.0, t / 0.015, (length - t) / 0.015)
            return (bass + lead + pad + kick) * fade
        }
    }

    private static func wave(seconds: Double, sample: (Double) -> Double) -> Data {
        let rate = 22050
        let count = Int(seconds * Double(rate))
        var data = Data()
        data.reserveCapacity(44 + count * 2)
        func four(_ text: String) { data.append(contentsOf: text.utf8) }
        func u16(_ v: UInt16) { var n = v.littleEndian; Swift.withUnsafeBytes(of: &n) { data.append(contentsOf: $0) } }
        func u32(_ v: UInt32) { var n = v.littleEndian; Swift.withUnsafeBytes(of: &n) { data.append(contentsOf: $0) } }
        four("RIFF"); u32(UInt32(36 + count * 2)); four("WAVE"); four("fmt "); u32(16)
        u16(1); u16(1); u32(UInt32(rate)); u32(UInt32(rate * 2)); u16(2); u16(16)
        four("data"); u32(UInt32(count * 2))
        for i in 0..<count {
            let v = Int16(max(-1.0, min(1.0, sample(Double(i) / Double(rate)))) * 30000.0)
            u16(UInt16(bitPattern: v))
        }
        return data
    }
}
