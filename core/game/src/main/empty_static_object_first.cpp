class EmptyStaticObjectFirst {
public:
    EmptyStaticObjectFirst();
};

inline EmptyStaticObjectFirst::EmptyStaticObjectFirst() {
}

static EmptyStaticObjectFirst sEmptyStaticObjectFirst;
