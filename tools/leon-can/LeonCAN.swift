// Leon CAN: okienko na Maca. Dwie zakładki:
// „Symulator” (test na biurku): lewa połowa to przyciski kierownicy -> USB -> ESP32 "kierownica" -> CAN,
//   prawa to podgląd z ESP32 "auto" (co odebrało z CAN i co wysłało do telefonu przez Bluetooth).
// „Podsłuch CAN” (w aucie): wszystkie ramki z ESP32 "auto", nagranie tła i podświetlanie tego,
//   co zmienia się po naciśnięciu przycisku. Log zapisuje się sam do ~/Documents/LeonCAN-logi.
// Płytki znajdowane same: aplikacja otwiera porty USB i pyta "WHO", płytka odpowiada swoją rolą.
// Protokół opisany w firmware/leon/leon.ino.

import Darwin
import SwiftUI

// MARK: - Port szeregowy

@MainActor
final class SerialPort {
  let path: String
  var onLine: ((String) -> Void)?
  var onClose: (() -> Void)?
  private var fd: Int32 = -1
  private var source: DispatchSourceRead?
  private var buffer = [UInt8]()

  init(path: String) { self.path = path }

  var name: String { (path as NSString).lastPathComponent.replacingOccurrences(of: "cu.", with: "") }

  func open() -> Bool {
    fd = Darwin.open(path, O_RDWR | O_NOCTTY | O_NONBLOCK)
    guard fd >= 0 else { return false }
    var t = termios()
    tcgetattr(fd, &t)
    cfmakeraw(&t)
    cfsetspeed(&t, speed_t(B115200))
    t.c_cflag |= tcflag_t(CLOCAL | CREAD)
    t.c_cflag &= ~tcflag_t(HUPCL)
    tcsetattr(fd, TCSANOW, &t)
    // DTR i RTS w tym samym stanie: ESP32 pracuje normalnie (nie resetuje się, nie wchodzi w tryb wgrywania).
    var bits: Int32 = TIOCM_DTR | TIOCM_RTS
    _ = ioctl(fd, 0x8004_746B /* TIOCMBIC */, &bits)

    let src = DispatchSource.makeReadSource(fileDescriptor: fd, queue: .main)
    src.setEventHandler { [weak self] in MainActor.assumeIsolated { self?.readAvailable() } }
    let fdToClose = fd
    src.setCancelHandler { Darwin.close(fdToClose) }
    src.resume()
    source = src
    return true
  }

  func send(_ line: String) {
    guard fd >= 0 else { return }
    let bytes = Array((line + "\n").utf8)
    _ = bytes.withUnsafeBytes { Darwin.write(fd, $0.baseAddress, $0.count) }
  }

  func close() {
    guard fd >= 0 else { return }
    source?.cancel()
    source = nil
    fd = -1
  }

  private func readAvailable() {
    var chunk = [UInt8](repeating: 0, count: 4096)
    let n = Darwin.read(fd, &chunk, chunk.count)
    if n <= 0 {
      if n == 0 || (errno != EAGAIN && errno != EINTR) {   // płytka odłączona
        close()
        onClose?()
      }
      return
    }
    buffer.append(contentsOf: chunk[0..<n])
    while let i = buffer.firstIndex(of: UInt8(ascii: "\n")) {
      let line = String(decoding: buffer[..<i], as: UTF8.self).trimmingCharacters(in: .whitespacesAndNewlines)
      buffer.removeSubrange(...i)
      if !line.isEmpty { onLine?(line) }
    }
    if buffer.count > 65536 { buffer.removeAll() }
  }
}

// MARK: - Przyciski

struct Przycisk: Identifiable {
  let id: String      // nazwa w protokole: NEXT, PREV...
  let symbol: String  // na przycisku
  let wTelefonie: String
  let skrot: KeyEquivalent?

  // Kolejność jak na kierownicy, rzędami: lewe ramię (vol−, ▶ / vol+, ◀), prawe (⟳, ▲▲ / 🔇, ▼▼).
  static let wszystkie: [Przycisk] = [
    .init(id: "VOLDOWN", symbol: "vol −", wTelefonie: "nic (radio)", skrot: .downArrow),
    .init(id: "RIGHT", symbol: "▶", wTelefonie: "play / pauza", skrot: .space),
    .init(id: "VOLUP", symbol: "vol +", wTelefonie: "nic (radio)", skrot: .upArrow),
    .init(id: "LEFT", symbol: "◀", wTelefonie: "nic", skrot: nil),
    .init(id: "MODE", symbol: "↻", wTelefonie: "nic (radio: źródło)", skrot: nil),
    .init(id: "NEXT", symbol: "▲▲", wTelefonie: "następny utwór", skrot: .rightArrow),
    .init(id: "MUTE", symbol: "🔇", wTelefonie: "nic (radio)", skrot: nil),
    .init(id: "PREV", symbol: "▼▼", wTelefonie: "poprzedni utwór", skrot: .leftArrow),
  ]

  static func symbol(_ id: String) -> String { wszystkie.first { $0.id == id }?.symbol ?? id }
}

struct Wpis: Identifiable {
  let id = UUID()
  let czas: Date
  let przycisk: String
  let dane: String
  let akcja: String
  let wyslano: Bool
}

// MARK: - Podsłuch: dane

/// Jedno ID z magistrali i to, co o nim wiemy.
struct IdStan: Identifiable {
  let id: String              // np. "5C1"
  let sortuj: UInt32
  var dane: [UInt8] = []
  var naSekunde = 0
  var zmianaBajtu = [Date?](repeating: nil, count: 8)   // kiedy dany bajt zmienił się ostatnio
  var tlo = Set<Int>()        // bajty, które zmieniały się w trakcie nagrywania tła
  var zmianyPozaTlem = 0
  var ostatniaZmianaPozaTlem: Date?
  var noweId = false          // pojawiło się dopiero po nagraniu tła
}

struct Zdarzenie: Identifiable {
  enum Rodzaj { case znacznik, zmiana, noweId, info }
  let id = UUID()
  let czas: Date
  let rodzaj: Rodzaj
  let tekst: String
}

enum Hex {
  static func bajty(_ hex: String) -> [UInt8] {
    guard hex != "-" else { return [] }
    let u = Array(hex.utf8)
    return stride(from: 0, to: u.count - 1, by: 2).compactMap {
      UInt8(String(decoding: u[$0...$0 + 1], as: UTF8.self), radix: 16)
    }
  }
  static func tekst(_ b: [UInt8]) -> String {
    b.isEmpty ? "(pusta)" : b.map { String(format: "%02X", $0) }.joined(separator: " ")
  }
  static func bajt(_ b: [UInt8], _ i: Int) -> String { i < b.count ? String(format: "%02X", b[i]) : "--" }
}

// MARK: - Stan aplikacji

@MainActor
final class Model: ObservableObject {
  @Published var kierownicaPort: String?
  @Published var autoPort: String?
  @Published var kierownicaCan: String?   // "OK" / "ZLE"
  @Published var autoCan: String?
  @Published var bluetooth: Bool?
  @Published var ostatniTx = ""
  @Published var log: [Wpis] = []

  // Podsłuch. Ramek jest dużo, więc idki i zdarzenia nie są @Published: widok odświeża się
  // 4 razy na sekundę przez `odswiez`.
  @Published var odswiez = 0
  @Published var podsluchWl = false
  @Published var predkoscAuto = "?"
  @Published var ramekNaSek = 0
  @Published var pominieteNaSek = 0
  @Published var szum: Bool?               // kierownica udaje ruch auta (test na biurku)
  @Published var tloDo: Date?              // nagrywanie tła trwa do tej chwili
  @Published var tloGotowe = false
  @Published var plikLogu: URL?
  private(set) var idki: [String: IdStan] = [:]
  private(set) var zdarzenia: [Zdarzenie] = []
  var ignorowane = Set<String>()
  private var naSekundeTeraz: [String: Int] = [:]
  private var plik: FileHandle?
  private var brudne = false

  private var ports: [String: SerialPort] = [:]     // ścieżka -> port
  private var role: [String: String] = [:]          // ścieżka -> KIEROWNICA / AUTO
  private var timer: Timer?
  private var timerWidoku: Timer?

  func start() {
    skanuj()
    timer = Timer.scheduledTimer(withTimeInterval: 1.0, repeats: true) { [weak self] _ in
      MainActor.assumeIsolated { self?.skanuj() }
    }
    timerWidoku = Timer.scheduledTimer(withTimeInterval: 0.25, repeats: true) { [weak self] _ in
      MainActor.assumeIsolated { self?.tyknij() }
    }
  }

  private func tyknij() {
    if let koniec = tloDo, Date() >= koniec {
      tloDo = nil
      tloGotowe = true
      let bajty = idki.values.reduce(0) { $0 + $1.tlo.count }
      dodaj(.info, "Tło nagrane (\(idki.count) ID). Bajty zmieniające się same są szare, łącznie: \(bajty). "
        + "Teraz kliknij znacznik i naciśnij przycisk na kierownicy.")
    }
    if brudne || podsluchWl || tloDo != nil {
      brudne = false
      odswiez &+= 1
    }
  }

  /// Otwiera nowe porty USB płytek i pyta nierozpoznane o rolę.
  private func skanuj() {
    let dev = (try? FileManager.default.contentsOfDirectory(atPath: "/dev")) ?? []
    let sciezki = dev.filter { $0.hasPrefix("cu.usbserial") || $0.hasPrefix("cu.SLAB") || $0.hasPrefix("cu.wchusbserial") }
      .map { "/dev/" + $0 }
    for p in sciezki where ports[p] == nil {
      let port = SerialPort(path: p)
      guard port.open() else { continue }
      port.onLine = { [weak self] line in self?.obsluz(line, z: p) }
      port.onClose = { [weak self] in self?.zamknij(p) }
      ports[p] = port
    }
    for (p, port) in ports where role[p] == nil { port.send("WHO") }
  }

  private func zamknij(_ p: String) {
    ports[p] = nil
    switch role.removeValue(forKey: p) {
    case "KIEROWNICA": kierownicaPort = nil; kierownicaCan = nil; szum = nil
    case "AUTO":
      autoPort = nil; autoCan = nil; bluetooth = nil
      if podsluchWl { dodaj(.info, "Płytka „auto” odłączona: podsłuch przerwany.") }
      podsluchWl = false; predkoscAuto = "?"; zamknijLog()
    default: break
    }
  }

  private func obsluz(_ line: String, z p: String) {
    let s = line.split(separator: " ").map(String.init)
    guard let cmd = s.first else { return }
    let nazwa = ports[p]?.name ?? p
    switch cmd {
    case "ROLE" where s.count > 1:
      role[p] = s[1]
      if s[1] == "KIEROWNICA" { kierownicaPort = nazwa } else { autoPort = nazwa }
    case "DIAG" where s.count > 2 && s[1] == "CRX":
      if role[p] == "KIEROWNICA" { kierownicaCan = s[2] } else { autoCan = s[2] }
    case "BT" where s.count > 1:
      bluetooth = s[1] == "ON"
    case "TX" where s.count > 2:
      ostatniTx = "\(Przycisk.symbol(s[1])): \(s[2] == "OK" ? "wysłano na CAN" : "błąd \(s[2])")"
    case "F" where s.count == 3 && role[p] == "AUTO":
      ramka(s[1], s[2])
    case "N" where s.count == 3:
      naSekundeTeraz[s[1]] = Int(s[2]) ?? 0
    case "S" where s.count >= 3:
      for k in idki.keys { idki[k]?.naSekunde = naSekundeTeraz[k] ?? 0 }
      naSekundeTeraz.removeAll()
      ramekNaSek = Int(s[1]) ?? 0
      pominieteNaSek = Int(s[2]) ?? 0
      zapisz("S", "", "\(s[1]) ramek, \(s[2]) pominiętych")
    case "SNIFF" where s.count > 1:
      podsluchWl = s[1] == "ON"
      wyczyscPodsluch()
      if podsluchWl {
        otworzLog()
        dodaj(.info, "Podsłuch włączony (\(predkoscAuto)). Krok 1: nagraj tło.")
      } else {
        zamknijLog()
      }
    case "SPEED" where s.count > 1:
      guard role[p] == "AUTO" else { break }
      if s[1] == "SZUKAM" {
        predkoscAuto = "szukam prędkości…"
      } else if s.count > 2 {
        predkoscAuto = "\(s[1]) kbit/s" + (s[2] == "BRAK" ? " (nic nie odebrano)" : "")
        if s[2] == "OK" { dodaj(.info, "Znaleziona prędkość: \(s[1]) kbit/s.") }
        if s[2] == "BRAK" {
          dodaj(.info, "Na żadnej prędkości nic nie przyszło: sprawdź stacyjkę, CAN-H/CAN-L i masę.")
        }
      }
      zapisz("SPEED", "", s.dropFirst().joined(separator: " "))
    case "DIAG" where s.count > 3 && s[1] == "SPEED":
      dodaj(.info, "Próba \(s[2]) kbit/s: \(s[3].replacingOccurrences(of: "ramek=", with: "")) ramek.")
    case "SZUM" where s.count > 1:
      szum = s[1] == "ON"
    case "RX" where s.count >= 4:
      // RX <bajty...> <NAZWA> <AKCJA> <BT|NOBT>
      let bt = s[s.count - 1], akcja = s[s.count - 2], przycisk = s[s.count - 3]
      let dane = s[1..<(s.count - 3)].joined(separator: " ")
      log.insert(Wpis(czas: Date(), przycisk: przycisk, dane: dane,
                      akcja: akcja, wyslano: akcja != "-" && bt == "BT"), at: 0)
      if log.count > 200 { log.removeLast() }
    default:
      break
    }
  }

  // MARK: Podsłuch

  private func ramka(_ id: String, _ hex: String) {
    let teraz = Date()
    let nowe = Hex.bajty(hex)
    zapisz("F", id, hex)
    brudne = true
    guard var s = idki[id] else {
      var s = IdStan(id: id, sortuj: UInt32(id, radix: 16) ?? 0, dane: nowe)
      if tloGotowe {
        s.noweId = true
        s.ostatniaZmianaPozaTlem = teraz
        if !ignorowane.contains(id) { dodaj(.noweId, "NOWE ID \(id): \(Hex.tekst(nowe))") }
      }
      idki[id] = s
      return
    }
    let stare = s.dane
    let zmienione = (0..<min(8, max(stare.count, nowe.count))).filter {
      $0 >= stare.count || $0 >= nowe.count || stare[$0] != nowe[$0]
    }
    for i in zmienione { s.zmianaBajtu[i] = teraz }
    if tloDo != nil {
      s.tlo.formUnion(zmienione)
    } else if tloGotowe && !ignorowane.contains(id) {
      let istotne = zmienione.filter { !s.tlo.contains($0) }
      if !istotne.isEmpty {
        s.zmianyPozaTlem += 1
        s.ostatniaZmianaPozaTlem = teraz
        let opis = istotne.map { "bajt \($0): \(Hex.bajt(stare, $0)) → \(Hex.bajt(nowe, $0))" }
          .joined(separator: ", ")
        dodaj(.zmiana, "\(id)   \(opis)      [\(Hex.tekst(nowe))]")
      }
    }
    s.dane = nowe
    idki[id] = s
  }

  private func dodaj(_ r: Zdarzenie.Rodzaj, _ tekst: String) {
    zdarzenia.insert(Zdarzenie(czas: Date(), rodzaj: r, tekst: tekst), at: 0)
    if zdarzenia.count > 2000 { zdarzenia.removeLast() }
    if r != .zmiana && r != .noweId { zapisz("INFO", "", tekst) }
    brudne = true
  }

  private func wyczyscPodsluch() {
    idki.removeAll()
    naSekundeTeraz.removeAll()
    tloDo = nil
    tloGotowe = false
    ramekNaSek = 0
    pominieteNaSek = 0
    brudne = true
  }

  var idkiPosortowane: [IdStan] { idki.values.sorted { $0.sortuj < $1.sortuj } }

  func przelaczPodsluch() { wyslijDoAuto(podsluchWl ? "SNIFF OFF" : "SNIFF ON") }
  func ustawPredkosc(_ k: String) { wyslijDoAuto("SPEED \(k)") }

  func nagrajTlo(sekund: Double = 30) {
    for k in idki.keys {
      idki[k]?.tlo.removeAll()
      idki[k]?.zmianyPozaTlem = 0
      idki[k]?.ostatniaZmianaPozaTlem = nil
      idki[k]?.noweId = false
    }
    tloGotowe = false
    tloDo = Date().addingTimeInterval(sekund)
    dodaj(.info, "Nagrywam tło przez \(Int(sekund)) s: nic nie dotykaj w aucie.")
  }

  func znacznik(_ tekst: String) {
    let t = tekst.trimmingCharacters(in: .whitespaces)
    guard !t.isEmpty else { return }
    zdarzenia.insert(Zdarzenie(czas: Date(), rodzaj: .znacznik, tekst: "▶ NACISKAM: \(t)"), at: 0)
    zapisz("ZNACZNIK", "", t)
    brudne = true
  }

  func przelaczIgnoruj(_ id: String) {
    if ignorowane.remove(id) == nil { ignorowane.insert(id) }
    brudne = true
  }

  func wyczyscZdarzenia() {
    zdarzenia.removeAll()
    brudne = true
  }

  func ustawSzum(_ wl: Bool) {
    guard let sciezka = role.first(where: { $0.value == "KIEROWNICA" })?.key else { return }
    ports[sciezka]?.send("SZUM \(wl ? "ON" : "OFF")")
  }

  private func wyslijDoAuto(_ polecenie: String) {
    guard let sciezka = role.first(where: { $0.value == "AUTO" })?.key else { return }
    ports[sciezka]?.send(polecenie)
  }

  // MARK: Log do pliku (CSV, średnik): czas;typ;id;dane

  static let folderLogow = FileManager.default.homeDirectoryForCurrentUser
    .appendingPathComponent("Documents/LeonCAN-logi")
  private static let formatCzasu: DateFormatter = {
    let f = DateFormatter()
    f.dateFormat = "yyyy-MM-dd HH:mm:ss.SSS"
    return f
  }()

  private func otworzLog() {
    zamknijLog()
    let fm = FileManager.default
    try? fm.createDirectory(at: Self.folderLogow, withIntermediateDirectories: true)
    let f = DateFormatter()
    f.dateFormat = "yyyy-MM-dd-HHmmss"
    let url = Self.folderLogow.appendingPathComponent("podsluch-\(f.string(from: Date())).csv")
    guard fm.createFile(atPath: url.path, contents: Data("czas;typ;id;dane\n".utf8)),
          let h = try? FileHandle(forWritingTo: url) else {
      dodaj(.info, "Nie udało się utworzyć pliku logu w \(Self.folderLogow.path).")
      return
    }
    h.seekToEndOfFile()
    plik = h
    plikLogu = url
  }

  private func zamknijLog() {
    try? plik?.close()
    plik = nil
  }

  private func zapisz(_ typ: String, _ id: String, _ dane: String) {
    guard let plik else { return }
    let linia = "\(Self.formatCzasu.string(from: Date()));\(typ);\(id);\(dane)\n"
    try? plik.write(contentsOf: Data(linia.utf8))
  }

  func nacisnij(_ p: Przycisk) {
    guard let sciezka = role.first(where: { $0.value == "KIEROWNICA" })?.key else {
      ostatniTx = "brak płytki „kierownica” na USB"
      return
    }
    ports[sciezka]?.send("BTN \(p.id)")
  }
}

// MARK: - Widok

struct ContentView: View {
  @StateObject private var model = Model()

  var body: some View {
    TabView {
      symulator.tabItem { Text("Symulator (biurko)") }
      PodsluchView(model: model).tabItem { Text("Podsłuch CAN (auto)") }
    }
    .padding(.top, 6)
    .frame(minWidth: 1000, minHeight: 620)
    .onAppear { model.start() }
  }

  private var symulator: some View {
    HStack(alignment: .top, spacing: 0) {
      kierownica.frame(width: 340)
      Divider()
      auto.frame(minWidth: 420)
    }
  }

  private var kierownica: some View {
    VStack(alignment: .leading, spacing: 14) {
      naglowek("Kierownica", port: model.kierownicaPort, can: model.kierownicaCan)
      let p = Przycisk.wszystkie
      Text("lewe ramię").font(.caption).foregroundStyle(.secondary)
      Grid(horizontalSpacing: 10, verticalSpacing: 10) {
        GridRow { przycisk(p[0]); przycisk(p[1]) }
        GridRow { przycisk(p[2]); przycisk(p[3]) }
      }
      .disabled(model.kierownicaPort == nil)
      Text("prawe ramię").font(.caption).foregroundStyle(.secondary)
      Grid(horizontalSpacing: 10, verticalSpacing: 10) {
        GridRow { przycisk(p[4]); przycisk(p[5]) }
        GridRow { przycisk(p[6]); przycisk(p[7]) }
      }
      .disabled(model.kierownicaPort == nil)
      Text(model.ostatniTx.isEmpty ? " " : model.ostatniTx)
        .font(.callout).foregroundStyle(.secondary)
      Spacer()
      Text("Skróty: ← → poprzedni / następny, spacja ▶ (play / pauza), ↑ ↓ głośność.")
        .font(.caption).foregroundStyle(.secondary)
    }
    .padding(20)
  }

  private func przycisk(_ p: Przycisk) -> some View {
    let b = Button { model.nacisnij(p) } label: {
      VStack(spacing: 2) {
        Text(p.symbol).font(.title2.weight(.semibold))
        Text(p.wTelefonie).font(.caption2).foregroundStyle(.secondary)
      }
      .frame(maxWidth: .infinity, minHeight: 48)
    }
    .buttonStyle(.bordered)
    return Group {
      if let k = p.skrot { b.keyboardShortcut(k, modifiers: []) } else { b }
    }
  }

  private var auto: some View {
    VStack(alignment: .leading, spacing: 12) {
      naglowek("Auto", port: model.autoPort, can: model.autoCan)
      bluetoothStatus
      HStack {
        Text("Odebrane z CAN").font(.headline)
        Spacer()
        Button("Wyczyść") { model.log.removeAll() }.disabled(model.log.isEmpty)
      }
      List(model.log) { w in
        HStack(spacing: 12) {
          Text(w.czas, format: .dateTime.hour().minute().second())
            .font(.body.monospacedDigit()).foregroundStyle(.secondary)
          Text(Przycisk.symbol(w.przycisk)).font(.body.weight(.semibold)).frame(width: 56, alignment: .leading)
          Text("0x5C1: \(w.dane)").font(.caption.monospaced()).foregroundStyle(.secondary)
          Spacer()
          Text(opisAkcji(w)).foregroundStyle(w.wyslano ? Color.green : Color.secondary)
        }
      }
      .overlay {
        if model.log.isEmpty {
          Text("Naciśnij przycisk po lewej.").foregroundStyle(.secondary)
        }
      }
    }
    .padding(20)
  }

  private var bluetoothStatus: some View {
    Group {
      switch model.bluetooth {
      case .some(true):
        Label("Telefon połączony przez Bluetooth", systemImage: "iphone.radiowaves.left.and.right")
          .foregroundStyle(.green)
      case .some(false):
        Label("Telefon niepołączony: iPhone → Ustawienia → Bluetooth → „Kierownica Leon”",
              systemImage: "iphone.slash")
          .foregroundStyle(.orange)
      case .none:
        Label("Bluetooth: brak danych", systemImage: "questionmark.circle").foregroundStyle(.secondary)
      }
    }
    .font(.callout)
  }

  private func opisAkcji(_ w: Wpis) -> String {
    let nazwa: String
    switch w.akcja {
    case "NASTEPNY": nazwa = "⏭ następny utwór"
    case "POPRZEDNI": nazwa = "⏮ poprzedni utwór"
    case "PLAY_PAUZA": nazwa = "⏯ play / pauza"
    default: return "bez akcji w telefonie"
    }
    return w.wyslano ? "\(nazwa) → telefon" : "\(nazwa): brak połączenia BT"
  }

  private func naglowek(_ tytul: String, port: String?, can: String?) -> some View {
    VStack(alignment: .leading, spacing: 4) {
      Text(tytul).font(.title.weight(.bold))
      HStack(spacing: 6) {
        Circle().fill(port == nil ? Color.red : Color.green).frame(width: 8, height: 8)
        Text(port.map { "USB: \($0)" } ?? "płytka niepodłączona").font(.callout)
        if let can {
          Text(can == "OK" ? "· moduł CAN OK" : "· moduł CAN: sprawdź przewody")
            .font(.callout).foregroundStyle(can == "OK" ? Color.secondary : Color.red)
        }
      }
    }
  }
}

// MARK: - Widok podsłuchu

struct PodsluchView: View {
  @ObservedObject var model: Model
  @State private var predkosc = "AUTO"
  @State private var tylkoZmiany = false
  @State private var wlasnyZnacznik = ""

  private static let czas: DateFormatter = {
    let f = DateFormatter()
    f.dateFormat = "HH:mm:ss.SS"
    return f
  }()

  var body: some View {
    let _ = model.odswiez   // odświeżanie 4×/s
    VStack(alignment: .leading, spacing: 12) {
      status
      kroki
      HStack(alignment: .top, spacing: 12) {
        tabela.frame(minWidth: 520)
        zdarzenia.frame(minWidth: 380)
      }
      if model.kierownicaPort != nil { biurko }
    }
    .padding(16)
  }

  // Pasek: płytka, prędkość, start/stop
  private var status: some View {
    HStack(spacing: 14) {
      Circle().fill(model.autoPort == nil ? Color.red : Color.green).frame(width: 9, height: 9)
      Text(model.autoPort.map { "Płytka „auto”: \($0)" } ?? "Płytka „auto” niepodłączona")
      if model.autoCan == "ZLE" {
        Text("moduł CAN: sprawdź przewody RX/TX").foregroundStyle(.red)
      }
      Text("CAN: \(model.predkoscAuto)").foregroundStyle(.secondary)
      if model.podsluchWl {
        Text("\(model.ramekNaSek) ramek/s · \(model.idki.count) ID").monospacedDigit()
        if model.pominieteNaSek > 0 {
          Text("USB nie nadąża: \(model.pominieteNaSek)/s").foregroundStyle(.orange)
        }
      }
      Spacer()
      Picker("Prędkość", selection: $predkosc) {
        Text("szukaj sam").tag("AUTO")
        ForEach(["50", "100", "125", "250", "500"], id: \.self) { Text("\($0) kbit/s").tag($0) }
      }
      .frame(width: 200)
      Button("Ustaw") { model.ustawPredkosc(predkosc) }
      Button(model.podsluchWl ? "■ Zatrzymaj podsłuch" : "▶ Start podsłuchu") { model.przelaczPodsluch() }
        .buttonStyle(.borderedProminent)
        .tint(model.podsluchWl ? .red : .accentColor)
    }
    .font(.callout)
    .disabled(model.autoPort == nil)
  }

  // Krok 1: tło, krok 2: znaczniki
  private var kroki: some View {
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 10) {
        Text("1.").bold()
        if let koniec = model.tloDo {
          ProgressView().controlSize(.small)
          Text("Nagrywam tło… jeszcze \(max(0, Int(koniec.timeIntervalSinceNow.rounded(.up)))) s. Nic nie dotykaj.")
            .foregroundStyle(.orange)
        } else {
          Button(model.tloGotowe ? "Nagraj tło jeszcze raz (30 s)" : "Nagraj tło (30 s)") { model.nagrajTlo() }
            .disabled(!model.podsluchWl)
          Text(model.tloGotowe
               ? "Tło gotowe: bajty, które zmieniają się same, są szare i nie trafiają do zdarzeń."
               : "Stacyjka włączona, radio gra, nic nie naciskasz. Program zapamięta, co zmienia się samo.")
            .foregroundStyle(.secondary)
        }
      }
      HStack(spacing: 8) {
        Text("2.").bold()
        Text("Kliknij, co naciskasz, potem naciśnij to na kierownicy 3 razy:").foregroundStyle(.secondary)
        ForEach(Przycisk.wszystkie) { p in
          Button(p.symbol) { model.znacznik(p.symbol) }
        }
        TextField("inny…", text: $wlasnyZnacznik)
          .frame(width: 110)
          .onSubmit { model.znacznik(wlasnyZnacznik); wlasnyZnacznik = "" }
      }
      .disabled(!model.tloGotowe)
    }
    .font(.callout)
  }

  // Tabela: jedno ID w wierszu
  private var tabela: some View {
    VStack(alignment: .leading, spacing: 6) {
      HStack {
        Text("Ramki na magistrali").font(.headline)
        Spacer()
        Toggle("tylko zmienione po tle", isOn: $tylkoZmiany).toggleStyle(.checkbox)
      }
      HStack(spacing: 0) {
        Text("ID").frame(width: 80, alignment: .leading)
        Text("na s").frame(width: 50, alignment: .trailing)
        Text("dane: bajt 0 … 7").padding(.leading, 18)
        Spacer()
        Text("zmiany").frame(width: 60, alignment: .trailing)
      }
      .font(.caption).foregroundStyle(.secondary).padding(.horizontal, 8)
      let teraz = Date()
      let wiersze = model.idkiPosortowane.filter { !tylkoZmiany || $0.zmianyPozaTlem > 0 || $0.noweId }
      List(wiersze) { w in wiersz(w, teraz: teraz) }
        .font(.body.monospaced())
        .overlay {
          if wiersze.isEmpty {
            Text(model.podsluchWl ? "Czekam na ramki…" : "Kliknij „Start podsłuchu”.")
              .foregroundStyle(.secondary)
          }
        }
    }
  }

  private func wiersz(_ w: IdStan, teraz: Date) -> some View {
    let ignor = model.ignorowane.contains(w.id)
    let swieza = w.ostatniaZmianaPozaTlem.map { teraz.timeIntervalSince($0) < 3 } ?? false
    return HStack(spacing: 0) {
      HStack(spacing: 4) {
        Text(w.id).bold()
        if w.noweId { Text("nowe").font(.caption2).foregroundStyle(.purple) }
      }
      .frame(width: 80, alignment: .leading)
      Text("\(w.naSekunde)").frame(width: 50, alignment: .trailing).foregroundStyle(.secondary)
      HStack(spacing: 3) {
        ForEach(0..<8, id: \.self) { i in bajt(w, i, teraz: teraz) }
      }
      .padding(.leading, 18)
      Spacer()
      Text(ignor ? "ignor." : "\(w.zmianyPozaTlem)").frame(width: 60, alignment: .trailing)
        .foregroundStyle(w.zmianyPozaTlem > 0 && !ignor ? .primary : .secondary)
    }
    .opacity(ignor ? 0.4 : 1)
    .listRowBackground(swieza && !ignor ? Color.yellow.opacity(0.35) : Color.clear)
    .contextMenu {
      Button(ignor ? "Przestań ignorować \(w.id)" : "Ignoruj \(w.id) (zmienia się samo)") {
        model.przelaczIgnoruj(w.id)
      }
    }
  }

  private func bajt(_ w: IdStan, _ i: Int, teraz: Date) -> some View {
    let jest = i < w.dane.count
    let wTle = w.tlo.contains(i)
    let niedawno = w.zmianaBajtu[i].map { teraz.timeIntervalSince($0) < 1.5 } ?? false
    let tlo: Color = !niedawno ? .clear : (wTle ? Color.gray.opacity(0.25) : Color.orange.opacity(0.7))
    return Text(jest ? String(format: "%02X", w.dane[i]) : "  ")
      .padding(.horizontal, 3)
      .background(tlo, in: RoundedRectangle(cornerRadius: 3))
      .foregroundStyle(wTle ? .secondary : .primary)
  }

  // Zdarzenia: znaczniki i zmiany poza tłem
  private var zdarzenia: some View {
    VStack(alignment: .leading, spacing: 6) {
      HStack {
        Text("Zdarzenia (najnowsze na górze)").font(.headline)
        Spacer()
        if let url = model.plikLogu {
          Button("Log w Finderze") { NSWorkspace.shared.activateFileViewerSelecting([url]) }
        }
        Button("Wyczyść") { model.wyczyscZdarzenia() }.disabled(model.zdarzenia.isEmpty)
      }
      List(model.zdarzenia) { z in
        HStack(alignment: .firstTextBaseline, spacing: 8) {
          Text(Self.czas.string(from: z.czas)).font(.caption.monospacedDigit()).foregroundStyle(.secondary)
          Text(z.tekst)
            .font(z.rodzaj == .zmiana || z.rodzaj == .noweId ? .callout.monospaced() : .callout)
            .fontWeight(z.rodzaj == .znacznik ? .bold : .regular)
            .foregroundStyle(kolor(z.rodzaj))
            .textSelection(.enabled)
        }
      }
      .overlay {
        if model.zdarzenia.isEmpty {
          Text("Tu pojawi się, co zmieniło się po naciśnięciu przycisku.").foregroundStyle(.secondary)
        }
      }
    }
  }

  private func kolor(_ r: Zdarzenie.Rodzaj) -> Color {
    switch r {
    case .znacznik: return .blue
    case .zmiana: return .primary
    case .noweId: return .purple
    case .info: return .secondary
    }
  }

  // Test na biurku: płytka „kierownica” udaje auto
  private var biurko: some View {
    GroupBox {
      HStack(spacing: 10) {
        Toggle("Kierownica udaje ruch auta", isOn: Binding(get: { model.szum ?? false },
                                                         set: { model.ustawSzum($0) }))
        Text("przyciski:").foregroundStyle(.secondary)
        ForEach(Przycisk.wszystkie) { p in Button(p.symbol) { model.nacisnij(p) } }
        Spacer()
        Text(model.ostatniTx).foregroundStyle(.secondary)
      }
      .font(.callout)
    } label: {
      Text("Test na biurku (podłączona płytka „kierownica”)").font(.caption)
    }
  }
}

@main
struct LeonCANApp: App {
  var body: some Scene {
    WindowGroup("Leon CAN") { ContentView() }
      .windowResizability(.contentMinSize)
  }
}
