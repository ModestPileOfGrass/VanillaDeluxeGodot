class EmptyStaticObjectSecond {
public:
    EmptyStaticObjectSecond();
};

inline EmptyStaticObjectSecond::EmptyStaticObjectSecond() {
}

static EmptyStaticObjectSecond sEmptyStaticObjectSecond;
