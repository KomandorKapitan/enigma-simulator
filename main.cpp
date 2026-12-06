// Enigma machine simulator.
//
// Rotors and reflectors are stored as circular singly linked lists, so turning
// a rotor is a single pointer move instead of shifting an array.
// Symbols are numbered 1..N, where N is the alphabet size.

#include <cstdio>

struct Symbol {
    int value;
    Symbol* next;
};

// Circular list of symbols with a movable "current" pointer.
// Offsets are 1-based and counted from the current symbol.
class Ring {
public:
    Symbol* head = nullptr;
    Symbol* current = nullptr;
    int position = 1;
    int length = 0;

    void append(int value) {
        Symbol* node = new Symbol{value, nullptr};
        if (head == nullptr) {
            head = node;
        } else {
            current->next = node;
        }
        current = node;
        current->next = head;
        length++;
    }

    void setStartPosition(int start) {
        current = head;
        position = start;
        for (int i = 1; i < start; i++) {
            current = current->next;
        }
    }

    void rotate() {
        current = current->next;
        position = position % length + 1;
    }

    int symbolAt(int offset) const {
        const Symbol* node = current;
        for (int i = 1; i < offset; i++) {
            node = node->next;
        }
        return node->value;
    }

    // Returns 0 when the value is not on the ring.
    int offsetOf(int value) const {
        const Symbol* node = current;
        for (int offset = 1; offset <= length; offset++) {
            if (node->value == value) {
                return offset;
            }
            node = node->next;
        }
        return 0;
    }

    // Rings are copied shallowly when a rotor is placed in a machine, so the
    // nodes are released explicitly by the owner instead of in a destructor.
    void destroy() {
        Symbol* node = head;
        for (int i = 0; i < length; i++) {
            Symbol* next = node->next;
            delete node;
            node = next;
        }
        head = nullptr;
        current = nullptr;
        length = 0;
    }
};

struct Rotor {
    Ring wiring;  // output symbol for each input contact
    Ring labels;  // identity ring 1..N, turned together with the wiring
    int* notches = nullptr;
    int notchCount = 0;
    Rotor* next = nullptr;
    Rotor* prev = nullptr;
};

struct Reflector {
    Ring wiring;
};

class Enigma {
public:
    void addRotor(Rotor* rotor, int startPosition) {
        rotor->wiring.setStartPosition(startPosition);
        rotor->labels.setStartPosition(startPosition);
        rotor->next = nullptr;
        rotor->prev = last;
        if (first == nullptr) {
            first = rotor;
        } else {
            last->next = rotor;
        }
        last = rotor;
    }

    void setReflector(Reflector* newReflector) {
        reflector = newReflector;
        reflector->wiring.setStartPosition(1);
    }

    // Advances the rotors before a key press, including the double step of
    // the second rotor.
    void step() {
        Rotor* second = first->next;
        Rotor* third = second != nullptr ? second->next : nullptr;
        bool firstReachesNotch = reachesNotch(first);
        bool secondReachesNotch = second != nullptr && reachesNotch(second);

        if (third != nullptr && secondReachesNotch && stepState == SecondRotorMoved) {
            rotate(first);
            rotate(second);
            rotate(third);
        } else if (second != nullptr && firstReachesNotch && stepState != BeforeFirstKey) {
            rotate(first);
            rotate(second);
            stepState = SecondRotorMoved;
        } else {
            rotate(first);
        }

        if (stepState == BeforeFirstKey) {
            stepState = Running;
        }
    }

    int encode(int symbol) const {
        // Forward pass: first rotor to last rotor.
        for (const Rotor* rotor = first; rotor != nullptr; rotor = rotor->next) {
            symbol = rotor->labels.offsetOf(rotor->wiring.symbolAt(symbol));
        }

        symbol = reflector->wiring.symbolAt(symbol);

        // Backward pass: last rotor to first rotor.
        for (const Rotor* rotor = last; rotor != nullptr; rotor = rotor->prev) {
            symbol = rotor->wiring.offsetOf(rotor->labels.symbolAt(symbol));
        }
        return symbol;
    }

private:
    enum StepState { BeforeFirstKey, Running, SecondRotorMoved };

    Rotor* first = nullptr;
    Rotor* last = nullptr;
    Reflector* reflector = nullptr;
    StepState stepState = BeforeFirstKey;

    // True when the next turn moves the rotor into one of its notch positions.
    static bool reachesNotch(const Rotor* rotor) {
        int nextPosition = rotor->wiring.position % rotor->wiring.length + 1;
        for (int i = 0; i < rotor->notchCount; i++) {
            if (rotor->notches[i] == nextPosition) {
                return true;
            }
        }
        return false;
    }

    static void rotate(Rotor* rotor) {
        rotor->wiring.rotate();
        rotor->labels.rotate();
    }
};

static bool readInt(int& value) {
    return std::scanf("%d", &value) == 1;
}

static bool inRange(int value, int low, int high) {
    return value >= low && value <= high;
}

static int fail(const char* message) {
    std::fprintf(stderr, "Invalid input: %s\n", message);
    return 1;
}

// Reads N symbols into the ring and checks that they form a permutation of 1..N.
static bool readPermutation(Ring& ring, int alphabetSize) {
    bool* seen = new bool[alphabetSize + 1]();
    bool valid = true;
    for (int i = 0; i < alphabetSize && valid; i++) {
        int symbol;
        valid = readInt(symbol) && inRange(symbol, 1, alphabetSize) && !seen[symbol];
        if (valid) {
            seen[symbol] = true;
            ring.append(symbol);
        }
    }
    delete[] seen;
    return valid;
}

int main() {
    int alphabetSize;
    int rotorCount;
    if (!readInt(alphabetSize) || alphabetSize < 1) {
        return fail("alphabet size must be a positive integer");
    }
    if (!readInt(rotorCount) || rotorCount < 1) {
        return fail("rotor count must be a positive integer");
    }

    Rotor* rotors = new Rotor[rotorCount];
    for (int i = 0; i < rotorCount; i++) {
        if (!readPermutation(rotors[i].wiring, alphabetSize)) {
            return fail("rotor wiring must be a permutation of 1..N");
        }
        for (int symbol = 1; symbol <= alphabetSize; symbol++) {
            rotors[i].labels.append(symbol);
        }
        if (!readInt(rotors[i].notchCount) || rotors[i].notchCount < 0) {
            return fail("notch count must be a non-negative integer");
        }
        rotors[i].notches = new int[rotors[i].notchCount];
        for (int j = 0; j < rotors[i].notchCount; j++) {
            if (!readInt(rotors[i].notches[j])) {
                return fail("missing notch position");
            }
        }
    }

    int reflectorCount;
    if (!readInt(reflectorCount) || reflectorCount < 1) {
        return fail("reflector count must be a positive integer");
    }
    Reflector* reflectors = new Reflector[reflectorCount];
    for (int i = 0; i < reflectorCount; i++) {
        if (!readPermutation(reflectors[i].wiring, alphabetSize)) {
            return fail("reflector wiring must be a permutation of 1..N");
        }
    }

    int taskCount;
    if (!readInt(taskCount) || taskCount < 0) {
        return fail("task count must be a non-negative integer");
    }
    for (int task = 0; task < taskCount; task++) {
        int usedRotorCount;
        if (!readInt(usedRotorCount) || usedRotorCount < 1) {
            return fail("a machine needs at least one rotor");
        }

        // Each machine works on its own copies, so the same rotor definition
        // can be reused with a different start position.
        Enigma machine;
        Rotor* usedRotors = new Rotor[usedRotorCount];
        for (int i = 0; i < usedRotorCount; i++) {
            int rotorIndex;
            int startPosition;
            if (!readInt(rotorIndex) || !inRange(rotorIndex, 0, rotorCount - 1)) {
                return fail("rotor index out of range");
            }
            if (!readInt(startPosition) || !inRange(startPosition, 1, alphabetSize)) {
                return fail("rotor start position out of range");
            }
            usedRotors[i] = rotors[rotorIndex];
            machine.addRotor(&usedRotors[i], startPosition);
        }

        int reflectorIndex;
        if (!readInt(reflectorIndex) || !inRange(reflectorIndex, 0, reflectorCount - 1)) {
            return fail("reflector index out of range");
        }
        machine.setReflector(&reflectors[reflectorIndex]);

        // The message is a list of symbols terminated by 0.
        int symbol;
        while (readInt(symbol) && symbol != 0) {
            if (!inRange(symbol, 1, alphabetSize)) {
                return fail("message symbol out of range");
            }
            machine.step();
            std::printf("%d  ", machine.encode(symbol));
        }
        std::printf("\n");
        delete[] usedRotors;
    }

    for (int i = 0; i < rotorCount; i++) {
        rotors[i].wiring.destroy();
        rotors[i].labels.destroy();
        delete[] rotors[i].notches;
    }
    for (int i = 0; i < reflectorCount; i++) {
        reflectors[i].wiring.destroy();
    }
    delete[] reflectors;
    delete[] rotors;
    return 0;
}
