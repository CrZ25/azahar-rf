import org.citra.citra_emu.utils.FrameGenerationRates;
import java.util.List;

public class FrameGenerationRatesTest {
    public static void main(String[] args) {
        check(30, 120, List.of(2, 4));
        check(40, 120, List.of(3));
        check(60, 120, List.of(2));
        check(30, 90, List.of(3));
        check(20, 120, List.of(2, 3, 6));
        check(24, 120, List.of(5));
        check(30, 144, List.of());
        check(15, 120, List.of(2, 4, 8));
        check(0, 120, List.of());
        System.out.println("9 frame-generation rate checks passed");
    }
    static void check(int source, int refresh, List<Integer> expected) {
        if (!FrameGenerationRates.multipliers(source, refresh).equals(expected))
            throw new AssertionError(source + "/" + refresh);
    }
}
