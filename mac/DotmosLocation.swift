import SwiftUI
import CoreLocation
import AppKit

func config(_ region:String, _ lat:Double, _ lon:Double) -> String? {
    let label = region.trimmingCharacters(in:.whitespacesAndNewlines)
    guard !label.isEmpty, label.utf8.count <= 54, !label.contains(","),
          label.rangeOfCharacter(from:.controlCharacters) == nil,
          (3...54).contains(lat), (73...136).contains(lon) else {return nil}
    return label + String(format:",%.4f,%.4f",locale:Locale(identifier:"en_US_POSIX"),lat,lon)
}

final class Locator:NSObject, ObservableObject, CLLocationManagerDelegate {
    private let manager = CLLocationManager()
    private let geocoder = CLGeocoder()
    private var timer:Timer?
    private var waiting = false
    @Published var status = "请让 Mac 和桌搭子处在同一地点。"
    @Published var busy = false
    @Published var region = ""
    @Published var point: CLLocation?
    @Published var copied = false
    var value:String? {
        guard let c = point?.coordinate else {return nil}
        return config(region,c.latitude,c.longitude)
    }
    override init(){
        super.init()
        manager.desiredAccuracy = kCLLocationAccuracyHundredMeters
        manager.delegate = self
    }
    func start(){
        guard !busy else {return}
        point = nil; region = ""; copied = false; busy = true; waiting = false
        status = "正在请求 macOS 定位…"
        timer = Timer.scheduledTimer(withTimeInterval:45,repeats:false){[weak self] _ in
            self?.end("定位超时，请打开 Wi-Fi 和定位服务后重试。")
        }
        check()
    }
    private func check(){
        guard busy && !waiting else {return}
        switch manager.authorizationStatus {
        case .notDetermined: manager.requestWhenInUseAuthorization()
        case .denied,.restricted: end("请在系统设置的「隐私与安全性 → 定位服务」中允许定位。")
        default: waiting = true;manager.requestLocation()
        }
    }
    func locationManagerDidChangeAuthorization(_ manager: CLLocationManager){check()}
    func locationManager(_ manager:CLLocationManager,didFailWithError error:Error){
        if busy {end("未取得位置，请检查 Wi-Fi 和定位服务后重试。")}
    }
    private func end(_ message:String){
        busy = false;timer?.invalidate();timer = nil
        manager.stopUpdatingLocation();geocoder.cancelGeocode()
        status = message
    }
    func locationManager(_ manager:CLLocationManager,didUpdateLocations locations:[CLLocation]){
        guard busy, let p = locations.last else {return}
        guard p.horizontalAccuracy >= 0,abs(p.timestamp.timeIntervalSinceNow)<120 else {
            end("位置已过期或无效，请重试。");return
        }
        status = "正在查询城市和区县…"
        geocoder.reverseGeocodeLocation(p,preferredLocale:Locale(identifier:"zh_CN")){[weak self] places,error in
            guard let self, self.busy, error == nil || (error as? CLError)?.code != .geocodeCanceled else {return}
            let z = places?.first
            if let country=z?.isoCountryCode, !["CN","HK","MO","TW"].contains(country) {
                self.end("Dotmos 目前仅支持中国境内地点。");return
            }
            let city=z?.locality ?? z?.administrativeArea ?? ""
            let area=z?.subLocality ?? ""
            self.region=city + (city==area ? "" : area)
            self.point=p
            self.end("估计精度约 "+String(Int(p.horizontalAccuracy.rounded()))+" 米，请核对地区后复制。")
        }
    }
    func copy(){
        guard let value else {return}
        let paste=NSPasteboard.general
        paste.clearContents()
        copied=paste.setString(value,forType:.string)
    }
}

struct Panel:View {
    @StateObject private var locator=Locator()
    var body: some View {
        VStack(alignment:.leading,spacing:15){
            HStack {
                Image(systemName:"location.circle.fill").foregroundStyle(.red)
                Text("Dotmos  定位助手").fontWeight(.semibold)
                Spacer()
                if locator.busy {ProgressView().controlSize(.small)}
            }.font(.title2)
            Text(locator.status).fixedSize(horizontal:false,vertical:true)
            if locator.point != nil {
                TextField("输入城市及区县",text:$locator.region).onChange(of:locator.region){_ in locator.copied=false}
                Text(locator.value ?? "请填写中国境内地区名，不含英文逗号。").font(.system(.body,design:.monospaced)).textSelection(.enabled)
            }
            Divider()
            Text("仅单次调用系统定位与苹果地名查询。复制后粘贴到 Pet Manager → Dotmos → 所在地，保存并同步。桌搭子会向 Open-Meteo 发送坐标。")
                .foregroundStyle(.secondary).fixedSize(horizontal:false,vertical:true)
            HStack {
                Button("获取位置"){locator.start()}.disabled(locator.busy)
                Spacer()
                Button(locator.copied ? "已复制":"复制配置"){locator.copy()}.disabled(locator.value==nil).keyboardShortcut(.defaultAction)
            }
        }.padding(24).frame(width:456)
    }
}
final class AppDelegate:NSObject,NSApplicationDelegate{
    func applicationShouldTerminateAfterLastWindowClosed(_ sender:NSApplication)->Bool{true}
}
@main struct DotmosLocation:App {
    @NSApplicationDelegateAdaptor(AppDelegate.self) var delegate
    init(){
        if CommandLine.arguments.contains("--self-test"){
            precondition(config("郑州金水区",34.8,113.67)=="郑州金水区,34.8000,113.6700")
            precondition(config("a,b",34,114)==nil && config("",34,114)==nil && config("区域",80,0)==nil)
            print("config OK");exit(0)
        }
    }
    var body:some Scene{Window("Dotmos",id:"main"){Panel()}.windowResizability(.contentSize)}
}
