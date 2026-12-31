/// Offsets in whole minutes, applied after calculating the astronomical events.
public struct PrayerAdjustments: Sendable {
    public var fajr: Int
    public var sunrise: Int
    public var dhuhr: Int
    public var asr: Int
    public var maghrib: Int
    public var isha: Int

    public init(fajr: Int = 0, sunrise: Int = 0, dhuhr: Int = 0,
                asr: Int = 0, maghrib: Int = 0, isha: Int = 0) {
        self.fajr = fajr
        self.sunrise = sunrise
        self.dhuhr = dhuhr
        self.asr = asr
        self.maghrib = maghrib
        self.isha = isha
    }
}

public enum HighLatitudeRule: Int32, Sendable {
    case middleOfTheNight, seventhOfTheNight, twilightAngle

    /// Recommends one seventh of the night beyond 48 degrees latitude.
    public static func recommended(latitude: Double) -> Self {
        abs(latitude) > 48 ? .seventhOfTheNight : .middleOfTheNight
    }
}

public enum PolarCircleResolution: Int32, Sendable {
    case unresolved, aqrabBalad, aqrabYaum
}

public enum PrayerRounding: Int32, Sendable {
    case nearest, up, none
}

public enum Shafaq: Int32, Sendable {
    case general, ahmer, abyad
}

/// Editable settings for twilight angles, offsets, and high-latitude rules.
public struct PrayerCalculationParameters: Sendable {
    public var method: PrayerCalculationMethod?
    public var fajrAngle: Double
    public var ishaAngle: Double
    public var ishaInterval: Int
    public var maghribAngle: Double?
    public var madhab: PrayerMadhab = .hanafi
    public var adjustments = PrayerAdjustments()
    public var methodAdjustments = PrayerAdjustments()
    public var highLatitudeRule: HighLatitudeRule = .middleOfTheNight
    public var polarCircleResolution: PolarCircleResolution = .unresolved
    public var rounding: PrayerRounding = .nearest
    public var shafaq: Shafaq = .general

    /// Returns the fractions of the night used to limit Fajr and Isha.
    public func nightPortions() -> (fajr: Double, isha: Double) {
        switch highLatitudeRule {
        case .middleOfTheNight: (0.5, 0.5)
        case .seventhOfTheNight: (1.0 / 7, 1.0 / 7)
        case .twilightAngle: (fajrAngle / 60, ishaAngle / 60)
        }
    }

    /// Creates custom settings with dawn and dusk angles in degrees.
    public init(fajrAngle: Double, ishaAngle: Double, ishaInterval: Int = 0, maghribAngle: Double? = nil) {
        self.fajrAngle = fajrAngle
        self.ishaAngle = ishaAngle
        self.ishaInterval = ishaInterval
        self.maghribAngle = maghribAngle
    }
}

extension PrayerCalculationMethod {
    /// Builds editable calculation parameters for this preset.
    public func parameters(madhab: PrayerMadhab = .hanafi) -> PrayerCalculationParameters {
        let angles: (Double, Double)
        var interval = 0
        var maghrib: Double?
        var offsets = PrayerAdjustments()
        switch self {
        case .muslimWorldLeague: angles = (18, 17); offsets.dhuhr = 1
        case .egyptian: angles = (19.5, 17.5); offsets.dhuhr = 1
        case .karachi: angles = (18, 18); offsets.dhuhr = 1
        case .ummAlQura: angles = (18.5, 0); interval = 90
        case .dubai: angles = (18.2, 18.2); offsets = .init(sunrise: -3, dhuhr: 3, asr: 3, maghrib: 3)
        case .moonsightingCommittee: angles = (18, 18); offsets = .init(dhuhr: 5, maghrib: 3)
        case .northAmerica: angles = (15, 15); offsets.dhuhr = 1
        case .kuwait: angles = (18, 17.5)
        case .qatar: angles = (18, 0); interval = 90
        case .singapore: angles = (20, 18); offsets.dhuhr = 1
        case .tehran: angles = (17.7, 14); maghrib = 4.5
        case .turkey: angles = (18, 17); offsets = .init(sunrise: -7, dhuhr: 5, asr: 4, maghrib: 7)
        }
        var result = PrayerCalculationParameters(fajrAngle: angles.0, ishaAngle: angles.1,
                                                ishaInterval: interval, maghribAngle: maghrib)
        result.method = self
        result.madhab = madhab
        result.methodAdjustments = offsets
        if self == .singapore { result.rounding = .up }
        return result
    }
}
