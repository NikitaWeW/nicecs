#include "catch2/catch_test_macros.hpp"
#include "common.hpp"

#include <vector>
#include <set>

TEST_CASE("Sparse set tests", "[ecs][ecs::sparse_set]") {
    ecs::sparse_set<std::string> s;
    REQUIRE(s.empty());
    REQUIRE(s.size() == 0);
    s.emplace(1, "Position");
    s.emplace(2, "Velocity");
    s.emplace(3, "C");
    s.emplace(4, "D");
    s.emplace(5, "E");
    s.emplace(6, "F");
    REQUIRE(s.size() == 6);
    REQUIRE_FALSE(s.empty());

    REQUIRE_THROWS_AS(s.emplace(1), EcsException);

    s.erase(2);
    REQUIRE(s.size() == 5);
    REQUIRE(s.contains(1));
    REQUIRE_FALSE(s.contains(2));
    REQUIRE(s.contains(3));
    REQUIRE(s.contains(4));
    REQUIRE(s.contains(5));
    REQUIRE(s.contains(6));
    std::vector<std::string> expected1 = { "Position", "F", "C", "D", "E" };
    REQUIRE(s.dense() == expected1);

    s.erase(5);
    REQUIRE(s.size() == 4);
    REQUIRE_FALSE(s.contains(5));
    REQUIRE(s.dense().size() == 4);
    REQUIRE(std::find(s.dense().begin(), s.dense().end(), "Position") != s.dense().end());
    REQUIRE(std::find(s.dense().begin(), s.dense().end(), "D") != s.dense().end());

    {
        auto sparse = s.sparse();
        for(auto i : sparse)
            s.erase(i);
    }

    REQUIRE(s.dense().empty());
    REQUIRE(s.empty());
    REQUIRE(s.size() == 0);
    REQUIRE(s.sparse().empty());

    s.shrink_to_fit();

    REQUIRE(s.dense().capacity() == 0);
    REQUIRE(s.sparse().capacity() == 0);

    s.reserve(100);

    REQUIRE(s.dense().capacity() == 100);
    REQUIRE(s.sparse().capacity() == 100);

    REQUIRE_THROWS_AS(s.get(0), EcsException);
    REQUIRE_THROWS_AS(s.erase(0), EcsException);
    REQUIRE_NOTHROW(s[0]);
    s.erase(0);

    s.emplace(1, "Position");
    s.emplace(2, "Velocity");
    s.emplace(3, "C");
    s.emplace(4, "D");
    s.emplace(5, "E");
    s.emplace(6, "F");

    REQUIRE(s.dense().size() == 6);
    REQUIRE(s.sparse().size() == 6);

    s.clear();

    REQUIRE(s.dense().size() == 0);
    REQUIRE(s.sparse().size() == 0);
    REQUIRE(s.sparse().size() == 0);

    s.emplace(2, "Velocity");
    s.emplace(4, "D");
    s.emplace(6, "F");
    s.emplace(1, "Position");
    s.emplace(5, "E");
    s.emplace(3, "C");

    {
        std::vector<std::pair<std::size_t, std::string>> seen;
        for(auto it = s.begin(); it != s.end(); ++it) {
            auto [s, d] = *it;
            seen.emplace_back(s, d);
        }
        REQUIRE(seen.size() == 6);

        REQUIRE(seen[0].first == 2);
        REQUIRE(seen[0].second == "Velocity");
        REQUIRE(seen[1].first == 4);
        REQUIRE(seen[1].second == "D");
        REQUIRE(seen[2].first == 6);
        REQUIRE(seen[2].second == "F");
        REQUIRE(seen[3].first == 1);
        REQUIRE(seen[3].second == "Position");
        REQUIRE(seen[4].first == 5);
        REQUIRE(seen[4].second == "E");
        REQUIRE(seen[5].first == 3);
        REQUIRE(seen[5].second == "C");
    }

    {
        std::vector<std::string> seen;
        for(auto it = s.pDense(); it != s.pDense() + s.size(); ++it) {
            it->append(" Appended");
            seen.emplace_back(*it);
        }
        REQUIRE(seen.size() == 6);

        REQUIRE(seen[0] == "Velocity Appended");
        REQUIRE(seen[1] == "D Appended");
        REQUIRE(seen[2] == "F Appended");
        REQUIRE(seen[3] == "Position Appended");
        REQUIRE(seen[4] == "E Appended");
        REQUIRE(seen[5] == "C Appended");
    }

    s.clear();
    s.emplace(2, "Velocity");
    s.emplace(4, "D");
    s.emplace(6, "F");
    s.emplace(1, "Position");
    s.emplace(5, "E");
    s.emplace(3, "C");

    for(auto it = s.begin(); it != s.end(); ++it) {
        auto [s, d] = *it;
        if(s == 3)
            d = "Cucumber";
    }
    REQUIRE(s.get(3) == "Cucumber");

    auto it = s.begin();
    REQUIRE((it + 1) != it);
    auto pair1 = *(it + 1);
    REQUIRE(pair1.first == s.sparse()[1]);
    auto pr = it[2];
    REQUIRE(pr.second == "F");

    auto it2 = s.begin() + 3;
    REQUIRE((it2 - s.begin()) == 3);

    auto first = s.getDenseIndex(2);
    auto second = s.getDenseIndex(6);
    s.swap(first, second);
    REQUIRE(s.get(2) == "Velocity");
    REQUIRE(s.get(6) == "F");
    REQUIRE(s.dense().at(first) == "F");
    REQUIRE(s.dense().at(second) == "Velocity");
    REQUIRE(s.getDenseIndex(2) == second);
    REQUIRE(s.getDenseIndex(6) == first);
}
TEST_CASE("Emplacement of a aggregate type in the sparse set", "[ecs][ecs::sparse_set]") {
    ecs::sparse_set<Position> s;
    s.emplace(0, 0.0f, 0.0f);
    s.emplace(1, 0.1f, 0.1f);
    s.emplace(2, 0.2f, 0.2f);

    REQUIRE(s.contains(0));
    REQUIRE(s.contains(1));
    REQUIRE(s.contains(2));
    REQUIRE(s.get(0) == Position{ 0.0f, 0.0f });
    REQUIRE(s.get(1) == Position{ 0.1f, 0.1f });
    REQUIRE(s.get(2) == Position{ 0.2f, 0.2f });
}
TEST_CASE("Move only types") {
    static_assert(!std::is_copy_constructible_v<MoveOnly>);

    ecs::sparse_set<MoveOnly> s;
    s.emplace(0, 4);
    s.emplace(1, 1);
    s.emplace(2, 5);

    ecs::registry r;
    auto e = r.create(MoveOnly{ 9 });
    REQUIRE(r.contains<MoveOnly>(e));
    REQUIRE(r.get<MoveOnly>(e).val == 9);
    r.erase<MoveOnly>(e);
    r.emplace<MoveOnly>(e, 1);
    REQUIRE(r.contains<MoveOnly>(e));
    REQUIRE(r.get<MoveOnly>(e).val == 1);
    r.emplace<Position>(e);
}
TEST_CASE("EC tests", "[ecs][ecs::registry]") {
    ecs::registry reg;

    SECTION("entity creation and destruction") {
        ecs::entity e0 = reg.create();
        ecs::entity e1 = reg.create<Position>();
        ecs::entity e2 = reg.create<Position, Velocity>({ 0.1f, 10 }, { 1, 0 });
        ecs::entity e3 = 0;
        Position copythis{ 4, 2 };
        ecs::entity e4 = reg.create(copythis);
        REQUIRE(reg.size() == 4);
        std::uint32_t regSize = 0;
        for(auto it = reg.begin(); it != reg.end(); ++it) {
            ++regSize;
            REQUIRE(reg.valid(*it));
        }
        REQUIRE(regSize == reg.size());

        REQUIRE(reg.valid(e0));
        REQUIRE(reg.empty(e0));
        REQUIRE(reg.size(e0) == 0);
        REQUIRE_FALSE(reg.contains<Position>(e0));
        REQUIRE_FALSE(reg.contains<Velocity>(e0));

        REQUIRE(reg.valid(e1));
        REQUIRE_FALSE(reg.empty(e1));
        REQUIRE(reg.size(e1) == 1);
        REQUIRE(reg.contains<Position>(e1));
        REQUIRE_FALSE(reg.contains<Velocity>(e1));
        REQUIRE(reg.get<Position>(e1) == Position{ });

        REQUIRE(reg.valid(e2));
        REQUIRE_FALSE(reg.empty(e2));
        REQUIRE(reg.size(e2) == 2);
        REQUIRE(reg.contains<Position>(e2));
        REQUIRE(reg.contains<Velocity>(e2));
        REQUIRE(reg.get<Position>(e2) == Position{ 0.1f, 10 });
        REQUIRE(reg.get<Velocity>(e2) == Velocity{ 1, 0 });

        REQUIRE_FALSE(reg.valid(e3));
        REQUIRE_THROWS_AS(reg.contains<Position>(e3), EcsException);
        REQUIRE_THROWS_AS(reg.get<Position>(e3), EcsException);

        REQUIRE(reg.valid(e4));
        REQUIRE_FALSE(reg.empty(e4));
        REQUIRE(reg.size(e4) == 1);
        REQUIRE(reg.contains<Position>(e4));
        REQUIRE_FALSE(reg.contains<Velocity>(e4));
        REQUIRE(reg.get<Position>(e4) == Position{ 4, 2 });
        REQUIRE(copythis == Position{ 4, 2 });

        reg.destroy(e0);
        REQUIRE_FALSE(reg.valid(e0));
        REQUIRE(reg.size() == 3);

        reg.clear();
        REQUIRE(reg.size() == 0);
        REQUIRE_FALSE(reg.valid(e0));
        REQUIRE_FALSE(reg.valid(e1));
        REQUIRE_FALSE(reg.valid(e2));
        REQUIRE_FALSE(reg.valid(e4));
    }

    SECTION("component manipulation") {
        ecs::entity e = reg.create();
        REQUIRE(reg.valid(e));
        REQUIRE_FALSE(reg.contains<Position>(e));
        REQUIRE_FALSE(reg.contains<Velocity>(e));

        REQUIRE(reg.emplace<Position>(e, 0.0f, 1.0f) == Position{ 0.0f, 1.0f });
        REQUIRE(reg.valid(e));
        REQUIRE(reg.contains<Position>(e));
        REQUIRE(reg.get<Position>(e) == Position{ 0.0f, 1.0f });

        reg.erase<Position>(e);
        REQUIRE(reg.valid(e));
        REQUIRE_FALSE(reg.contains<Position>(e));
        REQUIRE(reg.empty(e));
        REQUIRE_THROWS_AS(reg.get<Position>(e), EcsException);
    }

    SECTION("registry component copy semantics") {
        auto e1 = reg.create<Health>(Health{ 42 });

        ecs::registry second = reg;

        REQUIRE(second.valid(e1));
        REQUIRE(second.contains<Health>(e1));
        CHECK(second.get<Health>(e1).hp == 42);

        second.get<Health>(e1).hp = 7;

        REQUIRE(reg.get<Health>(e1).hp != 7);
    }
    SECTION("registry entity copy semantics") {
        ecs::registry reg;

        std::vector<ecs::entity> original_ids;
        for(int i = 0; i < 10; ++i) {
            auto e = reg.create<Position, Health>(Position{ float(i), float(i) }, Health{ unsigned(i) });
            original_ids.push_back(e);
        }
        std::set<ecs::entity> all_ids(original_ids.begin(), original_ids.end());
        REQUIRE(all_ids.size() == original_ids.size());

        ecs::registry copy = reg;

        std::vector<ecs::entity> copy_ids;
        for(int i = 0; i < 10; ++i) {
            auto e = copy.create<Position, Health>(Position{ float(i + 100), float(i + 100) }, Health{ unsigned(i) + 100 });
            copy_ids.push_back(e);
        }

        REQUIRE(reg.size() == original_ids.size());
        REQUIRE(copy.size() == copy_ids.size() + original_ids.size());

        for(auto e : copy_ids) {
            REQUIRE(all_ids.find(e) == all_ids.end());
        }

        for(auto e : original_ids) {
            REQUIRE(reg.valid(e));
            REQUIRE(reg.contains<Position>(e));
            REQUIRE(reg.contains<Health>(e));
        }

        for(auto e : copy_ids) {
            REQUIRE(copy.valid(e));
            REQUIRE(copy.contains<Position>(e));
            REQUIRE(copy.contains<Health>(e));
        }
    }
}

// Too poor for c++ 20 
template<typename V>
ecs::size_t distance(V const &v) {
    ecs::size_t size = 0;
    for(auto _ : v) {
        ++size;
    }
    return size;
}

TEST_CASE("Views", "[ecs][ecs::view]") {
    ecs::registry reg;
    
    SECTION("View iterator persistence") {
        addEntities(reg, 100);
        // auto view1 = reg.view<Position, Velocity>(ecs::exclude<Health, Tag>{ });
        auto view = ecs::make_view(std::tuple(&reg.storage<Position>(), &reg.storage<Velocity>(), &reg.storage<Position>("position"_hs),
                                        &reg.storage<Velocity>("velocity"_hs)),
            std::tuple(&reg.storage<Health>(), &reg.storage<Tag>(), &reg.storage<Health>("health"_hs), &reg.storage<Tag>("tag"_hs)));
    
        ecs::size_t size1 = 0;
        ecs::size_t size2 = 0;
    
        for(auto it = view.begin(); it != view.end(); ++it) {
            ecs::entity e = *it;
            auto oldIt = it;
            REQUIRE(reg.valid(*it));
    
            REQUIRE(reg.storage<Position>().contains(*it));
            REQUIRE(reg.storage<Velocity>().contains(*it));
            REQUIRE(reg.storage<Position>("position"_hs).contains(*it));
            REQUIRE(reg.storage<Velocity>("velocity"_hs).contains(*it));
    
            REQUIRE_FALSE(reg.storage<Health>().contains(*it));
            REQUIRE_FALSE(reg.storage<Tag>().contains(*it));
            REQUIRE_FALSE(reg.storage<Health>("health"_hs).contains(*it));
            REQUIRE_FALSE(reg.storage<Tag>("tag"_hs).contains(*it));
    
            if(reg.contains<Original>(e)) {
                ++size1;
    
                REQUIRE(reg.storage<Position>().get(*it) == Position{1.0f, 2.0f});
                REQUIRE(reg.storage<Velocity>().get(*it) == Velocity{3.0f, 4.0f});
                REQUIRE(reg.storage<Position>("position"_hs).get(*it) == Position{5.0f, 6.0f});
                REQUIRE(reg.storage<Velocity>("velocity"_hs).get(*it) == Velocity{7.0f, 8.0f});
    
                auto newe = reg.create();
                reg.storage<Position>().emplace(newe, 9.0f, 10.0f);
                reg.storage<Velocity>().emplace(newe, 11.0f, 12.0f);
                reg.storage<Position>("position"_hs).emplace(newe, 13.0f, 14.0f);
                reg.storage<Velocity>("velocity"_hs).emplace(newe, 16.0f, 17.0f);
            } else {
                ++size2;
    
                REQUIRE(reg.storage<Position>().get(*it) == Position{9.0f, 10.0f});
                REQUIRE(reg.storage<Velocity>().get(*it) == Velocity{11.0f, 12.0f});
                REQUIRE(reg.storage<Position>("position"_hs).get(*it) == Position{13.0f, 14.0f});
                REQUIRE(reg.storage<Velocity>("velocity"_hs).get(*it) == Velocity{16.0f, 17.0f});
            }
    
            reg.storage<Velocity>().erase(*it);
            reg.storage<Position>("position"_hs).erase(*it);
            reg.storage<Tag>().emplace(*it);
            reg.storage<Health>("health"_hs).emplace(*it);
    
            REQUIRE(oldIt == it);
            REQUIRE(e == *it);
    
            REQUIRE(reg.valid(*it));
            reg.destroy(*it);
            REQUIRE_FALSE(reg.valid(*it));
            REQUIRE_FALSE(reg.valid(e));
    
            REQUIRE(oldIt == it);
            REQUIRE(e == *it);
    
            REQUIRE_FALSE(reg.storage<Position>().contains(*it));
            REQUIRE_FALSE(reg.storage<Velocity>().contains(*it));
            REQUIRE_FALSE(reg.storage<Position>("position"_hs).contains(*it));
            REQUIRE_FALSE(reg.storage<Velocity>("velocity"_hs).contains(*it));
        }
    
        REQUIRE(size1 == size2);
    }

    SECTION("View element correctness") {
        auto e0 = reg.create();
        auto e1 = reg.create<Position>();
        auto e2 = reg.create<Position, Velocity>();
        auto e3 = reg.create<Position>();
        auto e4 = reg.create<Velocity>();

        auto posView = reg.view<Position>();
        REQUIRE(distance(posView) == 3);
        auto it = posView.begin();
        REQUIRE(it != posView.end());
        REQUIRE(reg.valid(*it++));
        REQUIRE(reg.valid(*it));
        ++it;
        REQUIRE(reg.valid(*it));

        REQUIRE(std::find(posView.begin(), posView.endIt(), e0) == posView.endIt());
        REQUIRE(std::find(posView.begin(), posView.endIt(), e1) != posView.endIt());
        REQUIRE(std::find(posView.begin(), posView.endIt(), e2) != posView.endIt());
        REQUIRE(std::find(posView.begin(), posView.endIt(), e3) != posView.endIt());
        REQUIRE(std::find(posView.begin(), posView.endIt(), e4) == posView.endIt());

        auto posOnly = reg.view<Position>(ecs::exclude<Velocity>{ });
        REQUIRE(distance(posOnly) == 2);
        REQUIRE(std::find(posOnly.begin(), posOnly.endIt(), e0) == posOnly.endIt());
        REQUIRE(std::find(posOnly.begin(), posOnly.endIt(), e1) != posOnly.endIt());
        REQUIRE(std::find(posOnly.begin(), posOnly.endIt(), e2) == posOnly.endIt());
        REQUIRE(std::find(posOnly.begin(), posOnly.endIt(), e3) != posOnly.endIt());
        REQUIRE(std::find(posOnly.begin(), posOnly.endIt(), e4) == posOnly.endIt());

        auto velView = reg.view<Velocity>();
        REQUIRE(distance(posOnly) == 2);
        REQUIRE(std::find(velView.begin(), velView.endIt(), e0) == velView.endIt());
        REQUIRE(std::find(velView.begin(), velView.endIt(), e1) == velView.endIt());
        REQUIRE(std::find(velView.begin(), velView.endIt(), e2) != velView.endIt());
        REQUIRE(std::find(velView.begin(), velView.endIt(), e3) == velView.endIt());
        REQUIRE(std::find(velView.begin(), velView.endIt(), e4) != velView.endIt());
    }

    SECTION("Named storage views") {
        auto e0 = reg.create();
        auto e1 = reg.create();
        auto e2 = reg.create();
        auto e3 = reg.create();

        reg.storage<Position>("position_client"_hs).emplace(e0);
        reg.storage<Position>("position_server"_hs).emplace(e1);
        reg.storage<Velocity>("velocity_client"_hs).emplace(e2);
        reg.storage<Velocity>("velocity_server"_hs).emplace(e3);

        auto viewPosClient = ecs::make_view(std::make_tuple(&reg.storage<Position>("position_client"_hs)));
        auto viewPosServer = ecs::make_view(std::make_tuple(&reg.storage<Position>("position_server"_hs)));
        auto viewVelClient = ecs::make_view(std::make_tuple(&reg.storage<Velocity>("velocity_client"_hs)));
        auto viewVelServer = ecs::make_view(std::make_tuple(&reg.storage<Velocity>("velocity_server"_hs)));

        REQUIRE(viewPosClient.size() == 1);
        REQUIRE(viewPosServer.size() == 1);
        REQUIRE(viewVelClient.size() == 1);
        REQUIRE(viewVelServer.size() == 1);

        REQUIRE(*viewPosClient.begin() == e0);
        REQUIRE(*viewPosServer.begin() == e1);
        REQUIRE(*viewVelClient.begin() == e2);
        REQUIRE(*viewVelServer.begin() == e3);
    }

    SECTION("Range based for loops with storage modification") {
        std::uint32_t num = 20;
        for(std::uint32_t i = 0; i < num; ++i) {
            reg.create<Tag>();
        }

        for(auto e : reg.view<Tag>()) {
            REQUIRE(reg.valid(e));
            REQUIRE(reg.contains<Tag>(e));
            reg.erase<Tag>(e);
            REQUIRE_FALSE(reg.contains<Tag>(e));
            reg.emplace<Position>(e);
        }

        REQUIRE(distance(reg.view<Position>()) == num);
        REQUIRE(distance(reg.view<Tag>()) == 0);

        for(auto e : reg.view<Position>()) {
            reg.emplace<Tag>(e);
        }
        REQUIRE(distance(reg.view<Tag>()) == num);

        std::uint32_t size1 = 0;
        std::uint32_t size2 = 0;

        for(auto e : reg.view<Position>()) {
            if(reg.contains<Tag>(e)) {
                reg.create<Position>();
                ++size1;
            } else {
                ++size2;
            }
        }

        REQUIRE(size1 == num);
        REQUIRE(size2 == num);
    }
}
TEST_CASE("Version", "[ecs][ecs::registry]") {
    ecs::registry reg;
    auto e1 = reg.create();
    auto v1 = reg.version(e1);
    REQUIRE(v1 == 1);
    reg.destroy(e1);
    auto e2 = reg.create();
    REQUIRE(e1 == e2);
    auto v2 = reg.version(e2);
    REQUIRE(v2 == v1 + 1);
}

TEST_CASE("Registry example", "[ecs][ecs::registry]") {
    ecs::registry registry;

    for(auto i = 0u; i < 10u; ++i) {
        ecs::entity entity = registry.create();
        registry.emplace<Position>(entity, i * 1.f, i * 1.f);
        if(i % 2 == 0) {
            registry.emplace<Velocity>(entity, i * .1f, i * .1f);
        }
        if(i == 8) {
            registry.emplace<Tag>(entity);
        }
    }

    ecs::view view = registry.view<Position, Velocity>(ecs::exclude<Tag>{ });

    std::uint32_t size = 0;
    for(auto const &e : view) {
        ++size;
        registry.get<Position>(e).x += registry.get<Velocity>(e).dx; // component to get is not added
        registry.get<Position>(e).y += registry.get<Velocity>(e).dy;
    }
    REQUIRE(size == 4);
}

TEST_CASE("Registry storage", "[ecs][ecs::registry]") {
    ecs::registry reg;
    ecs::entity e0 = reg.create();

    reg.storage<Position>("position1"_hs).emplace(e0, 1.0f, 2.5f);
    REQUIRE_FALSE(reg.contains<Position>(e0));
    REQUIRE(reg.storage<Position>("position1"_hs).contains(e0));
    REQUIRE(reg.storage<Position>("position1"_hs).get(e0) == Position{ 1.0f, 2.5f });

    reg.emplace<Position>(e0, 3.0f, 4.5f);
    REQUIRE(reg.contains<Position>(e0));
    REQUIRE(reg.storage<Position>().contains(e0));
    REQUIRE(reg.storage<Position>().get(e0) == Position{ 3.0f, 4.5f });
    REQUIRE(reg.storage<Position>("position1"_hs).get(e0) == Position{ 1.0f, 2.5f });

    reg.storage<Position>("position1"_hs).erase(e0);
    REQUIRE(reg.contains<Position>(e0));
    REQUIRE_FALSE(reg.storage<Position>("position1"_hs).contains(e0));

    reg.storage<Position>("position2"_hs).emplace(e0, 5.0f, 6.5f);
    REQUIRE(reg.contains<Position>(e0));
    REQUIRE_FALSE(reg.storage<Position>("position1"_hs).contains(e0));
    REQUIRE(reg.storage<Position>("position2"_hs).contains(e0));
    REQUIRE(reg.storage<Position>("position2"_hs).get(e0) == Position{ 5.0f, 6.5f });

    for(auto const &[id, storage] : reg.storage()) {
        if(!storage->contains(e0)) {
            continue;
        }

        // Maybe query reflection here...
        if(id == "position2"_hs) {
            REQUIRE(*static_cast<Position *>(storage->data(e0)) == Position{ 5.0f, 6.5f });
            REQUIRE(storage->component_size() == sizeof(Position));
        } else if(id == ecs::get_component_id<Position>()) {
            auto const &pos = *static_cast<Position *>(storage->data(e0));
            REQUIRE(pos == Position{ 3.0f, 4.5f });
            REQUIRE(storage->component_size() == sizeof(Position));
        }
    }
}

/** \endcond */
