// Every car with a name: driven, parked in the garage, or down to its door on the wall.
#include "render/scene.hpp"
void Scene::drawCars(const Moment& now) {
    for (size_t n = 0; n < now.cars.size(); ++n)
        if (const V3 p = now.cars[n].p;
            !(n == 0 && now.hideOwnCar) && now.view.sees(p, 3) && len(p - now.view.eye) < 700)
            drawCar(now, {now.cars[n], now.look(n), now.hues[n], now.brakes[n], n == 0});
    for (const Moment::Parked& p : now.parked)
        if (now.view.sees(p.at.p, 3))
            drawCar(now, {p.at, p.look, p.hue, 0, false});
    for (const Moment::Hung& d : now.hung)
        if (now.view.sees(d.at, 1))
            drawDoor(d);
    glUseProgram(car.id);
    glUniform1f(car["uHue"], 0); // everything alive is drawn with the same program
}
/// Only the door out of the body of that car, flat against the wall.
void Scene::drawDoor(const Moment::Hung& d) {
    const CarSpec s = factory(d.model);
    const float top = s.door.z - .48f;
    // The side of a car leans in towards its roof, so the door is hung leaning out by as much
    const V3 out = norm(d.out - V3{0, .20f, 0}), up = norm(V3{0, 1, 0} + d.out * .20f), back = cross(out, up);
    const V3 p =
        d.at + d.out * .10f - out * (s.wide - .07f) - up * ((top - .24f) * .5f) - back * ((s.door.x + s.door.y) * .5f);
    Prog& with = paint(d.model);
    glUseProgram(with.id);
    glUniform4f(with["uAxle"], -s.front, s.rear, -.48f + s.radius + .01f, s.radius + .05f);
    glUniformMatrix4fv(with["uM"], 1, GL_FALSE, basis(out, up, back, p).m);
    glUniform1f(with["uHue"], d.hue);
    for (const char* none : {"uHurt", "uBrake", "uLit", "uFast", "uWorn"})
        glUniform1f(with[none], 0);
    glUniform4f(with["uSwap"], 0, 0, 0, 9);
    glUniform3f(with["uLeaf"], 1, 0, s.wide);
    glUniform4f(with["uDoor"], 2, s.door.x, s.door.y, top);
    glBindVertexArray(body[size_t(d.model)].vao);
    glDrawElements(GL_TRIANGLES, body[size_t(d.model)].n, GL_UNSIGNED_INT, nullptr);
    glUniform3f(with["uLeaf"], 0, 0, 0);
    glUniform4f(with["uDoor"], 0, 0, 0, 0);
}
void Scene::drawCar(const Moment& now, const Shown& s) {
    const Pose& at = s.at;
    const Car& c = *at.car;
    const Moment::Look look = s.look;
    const size_t m = size_t(look.model);
    Prog& with = paint(look.model);
    const float rock = s.mine ? now.rock : 0;
    const V3 over = at.r * std::cos(rock) + at.u * std::sin(rock);
    const M4 place = basis(over, cross(at.f, -over), -at.f, at.p + at.u * (s.mine ? now.lift : 0));
    float dents[Wear::kDents * 4] = {}, hurt = 0;
    for (int i = 0; look.wear && i < Wear::kDents; ++i) {
        const V3 p = Wear::place(i, c.s);
        const float deep = look.wear->dent[size_t(i)];
        dents[i * 4] = p.x, dents[i * 4 + 1] = p.y, dents[i * 4 + 2] = p.z, dents[i * 4 + 3] = deep;
        hurt = std::max(hurt, deep);
    }
    const float open = s.mine ? now.leaf : 0;
    auto shape = [&](Prog& p) {
        glUseProgram(p.id);
        glUniform4f(p["uAxle"], -c.s.front, c.s.rear, -.48f + c.s.radius + .01f, c.s.radius + (m ? .045f : .055f));
        glUniformMatrix4fv(p["uM"], 1, GL_FALSE, place.m);
        glUniform1f(p["uHurt"], hurt);
        glUniform4f(p["uDoor"], open > 0 ? now.leafSide : 0.f, c.s.door.x, c.s.door.y, c.s.door.z - .48f);
        glUniform3f(p["uLeaf"], now.leafSide, 0, c.s.wide);
        if (hurt > 0)
            glUniform4fv(p["uDent[0]"], Wear::kDents, dents);
    };
    shape(with);
    glUniform1f(with["uHue"], s.hue);
    glUniform1f(with["uBrake"], s.brake);
    glUniform1f(with["uLit"], s.brake);
    glUniform1f(with["uFast"], 0);
    glUniform1f(with["uWorn"], look.wear ? look.wear->rust : 0);
    static const V3 from[] = {{}, {.05f, .13f, .30f}, {.55f, .53f, .48f}, {.40f, .045f, .03f}, {.06f, .20f, .10f}};
    const int l = look.wear ? look.wear->door[0] : 0, r = look.wear ? look.wear->door[1] : 0;
    const V3 other = from[size_t(l ? l : r)];
    glUniform4f(with["uSwap"], other.x, other.y, other.z, l && r ? 0.f : l ? -1.f : r ? 1.f : 9.f);
    glBindVertexArray(body[m].vao);
    if (len(at.p - now.view.eye) < 25) { // big on the screen: find its front-most surface first, then colour only that
        shape(carDepth);
        glUniformMatrix4fv(carDepth["uVP"], 1, GL_FALSE, now.view.vp.m);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDrawElements(GL_TRIANGLES, body[m].n, GL_UNSIGNED_INT, nullptr);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glUseProgram(with.id);
    }
    glDrawElements(GL_TRIANGLES, body[m].n, GL_UNSIGNED_INT, nullptr);
    tiles.triangles += body[m].n / 3;
    if (open > 0) { // the door is the same body again, turned about its hinge, and nothing but the door
        glUniform3f(with["uLeaf"], now.leafSide, std::max(.001f, open), c.s.wide);
        glUniform4f(with["uDoor"], 2 * now.leafSide, c.s.door.x, c.s.door.y, c.s.door.z - .48f);
        glDrawElements(GL_TRIANGLES, body[m].n, GL_UNSIGNED_INT, nullptr);
        glUniform3f(with["uLeaf"], 0, 0, 0);
        glUniform4f(with["uDoor"], 0, 0, 0, 0);
    }
    glUniform1f(with["uHurt"], 0);
    for (int i = 0; i < 4; ++i) {
        const Wheel& wh = c.w[i];
        const bool front = i < 2, right = i & 1;
        const float st = front ? c.steer : 0;
        const V3 o = at.p + at.r * ((right ? 1.f : -1.f) * (c.s.track + (m ? 0.f : .03f))) +
                     at.u * (c.s.hub - (c.s.rest - wh.comp)) + at.f * (front ? c.s.front : -c.s.rear);
        const V3 f = at.f * std::cos(st) + at.r * std::sin(st), side = at.r * std::cos(st) - at.f * std::sin(st),
                 x = right ? side : -side;
        const V3 y = at.u * std::cos(wh.turn) + f * std::sin(wh.turn);
        const bool fast = std::fabs(wh.spin) > 24;
        glUniformMatrix4fv(with["uM"], 1, GL_FALSE, basis(x, y, cross(x, y), o).m);
        glUniform1f(with["uFast"], fast);
        const V3 rim = s.mine ? now.rim : V3{};
        glUniform3f(with["uRim"], rim.x, rim.y, rim.z);
        glBindVertexArray(wheels[m][fast].vao);
        glDrawElements(GL_TRIANGLES, wheels[m][fast].n, GL_UNSIGNED_INT, nullptr);
    }
    glUniform1f(with["uFast"], 0);
    glUniform1f(with["uLit"], 0);
    glUniform3f(with["uRim"], 0, 0, 0);
}
