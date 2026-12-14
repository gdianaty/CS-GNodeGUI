#include <functional>

#include <iostream>
#include <memory>

#include <QApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QMouseEvent>

#include "gnodegui/graph_viewer.hpp"
#include "gnodegui/logger.hpp"
#include "gnodegui/style.hpp"

using gngui::LinkEndpoints;

namespace
{
class TestNode : public gngui::NodeProxy
{
public:
  std::string get_id() const override { return id; }
  void        set_id(const std::string &value) override { id = value; }
  std::string get_caption() const override { return "Test"; }
  std::string get_category() const override { return "Test"; }
  std::string get_tool_tip_text() const override { return {}; }
  int         get_nports() const override { return 2; }
  std::string get_port_caption(int port) const override { return port ? "out" : "in"; }
  gngui::PortType get_port_type(int port) const override
  {
    return port ? gngui::PortType::OUT : gngui::PortType::IN;
  }
  std::string get_data_type(int) const override { return "float"; }
  void       *get_data_ref(int) const override { return nullptr; }

private:
  std::string id;
};

class TestViewer : public gngui::GraphViewer
{
public:
  TestViewer()
  {
    this->scene()->setParent(this);
    int x = 0;
    for (const auto &id : {"a", "b", "c"})
    {
      auto *proxy = new TestNode;
      proxy->setParent(this);
      this->add_node(proxy, QPointF(x, 0), id);
      x += 400;
    }
  }

  ~TestViewer() override
  {
    for (const auto &id : {"a", "b", "c"})
      this->erase_node(id);
  }

  // Exercise the callbacks installed on real GraphicsNodes by GraphViewer.
  void drag(const std::string &from, int from_port, const std::string &to, int to_port)
  {
    auto *source = this->get_graphics_node_by_id(from);
    auto *target = this->get_graphics_node_by_id(to);
    source->connection_started(source, from_port);
    source->connection_finished(source, from_port, target, to_port);
  }

  void delete_selection()
  {
    QKeyEvent event(QEvent::KeyPress, Qt::Key_Delete, Qt::NoModifier);
    QApplication::sendEvent(this, &event);
  }

  std::function<void(const LinkEndpoints &)> connect_request;
  std::function<void(const std::vector<std::string> &,
                     const std::vector<LinkEndpoints> &)>
      delete_request;

protected:
  void request_connection(const LinkEndpoints &link) override
  {
    if (connect_request)
      connect_request(link);
    else
      GraphViewer::request_connection(link);
  }

  void request_deletion(const std::vector<std::string>   &ids,
                        const std::vector<LinkEndpoints> &links) override
  {
    if (delete_request)
      delete_request(ids, links);
    else
      GraphViewer::request_deletion(ids, links);
  }
};

LinkEndpoints link_endpoints(gngui::GraphicsLink *link)
{
  return {link->get_node_out()->get_id(),
          link->get_node_out()->get_port_id(link->get_port_out_index()),
          link->get_node_in()->get_id(),
          link->get_node_in()->get_port_id(link->get_port_in_index())};
}

// --- minimal test harness (CopperSpice does not ship QtTest)

int         failures = 0;
std::string current_test;

// like QVERIFY / QCOMPARE: report and leave the current function on failure
#define VERIFY(condition)                                                                \
  do                                                                                     \
  {                                                                                      \
    if (!(condition))                                                                    \
    {                                                                                    \
      ++failures;                                                                        \
      std::cerr << "FAIL " << current_test << " (line " << __LINE__                      \
                << "): " #condition "\n";                                                \
      return;                                                                            \
    }                                                                                    \
  } while (false)

#define COMPARE(actual, expected) VERIFY((actual) == (expected))

// counts the emissions of a GraphViewer signal, like QSignalSpy::count()
template <typename... Args>
std::shared_ptr<int> spy(gngui::GraphViewer &viewer,
                         void (gngui::GraphViewer::*signal)(Args...))
{
  auto count = std::make_shared<int>(0);
  QObject::connect(&viewer, signal, &viewer, [count](Args...) { ++*count; });
  return count;
}

void mouse_click(QWidget                *widget,
                 Qt::MouseButton         button,
                 Qt::KeyboardModifiers   modifiers,
                 QPoint                  pos)
{
  QMouseEvent press(QEvent::MouseButtonPress, pos, button, button, modifiers);
  QApplication::sendEvent(widget, &press);
  QMouseEvent release(QEvent::MouseButtonRelease, pos, button, Qt::NoButton, modifiers);
  QApplication::sendEvent(widget, &release);
}


void rejected_connection(bool reverse)
{
  TestViewer viewer;
  auto completed = spy(viewer, &gngui::GraphViewer::connection_finished);
  int        requests = 0;
  viewer.connect_request = [&](const LinkEndpoints &link)
  {
    ++requests;
    VERIFY((link == LinkEndpoints{"a", "out", "b", "in"}));
    VERIFY(viewer.get_links().empty()); // temporary drag was already removed
  };

  if (reverse)
    viewer.drag("b", 0, "a", 1);
  else
    viewer.drag("a", 1, "b", 0);

  COMPARE(requests, 1);
  VERIFY(viewer.get_links().empty());
  COMPARE(*completed, 0);

  // Rejection must leave the next gesture usable.
  viewer.connect_request = {};
  viewer.drag("a", 1, "b", 0);
  COMPARE(viewer.get_links().size(), size_t(1));
  COMPARE(*completed, 1);
}

void rejected_replacement_preserves_existing_link()
{
  TestViewer viewer;
  viewer.add_link("a", "out", "b", "in");
  auto deleted = spy(viewer, &gngui::GraphViewer::connection_deleted);
  auto completed = spy(viewer, &gngui::GraphViewer::connection_finished);
  int        requests = 0;
  viewer.connect_request = [&](const LinkEndpoints &link)
  {
    ++requests;
    VERIFY((link == LinkEndpoints{"c", "out", "b", "in"}));
    COMPARE(viewer.get_links().size(), size_t(1));
  };
  viewer.drag("c", 1, "b", 0);

  COMPARE(requests, 1);
  COMPARE(viewer.get_links().size(), size_t(1));
  VERIFY((link_endpoints(viewer.get_links().front()) ==
           LinkEndpoints{"a", "out", "b", "in"}));
  COMPARE(*deleted, 0);
  COMPARE(*completed, 0);
  VERIFY(!viewer.get_graphics_node_by_id("b")->is_port_available(0));
}

void accepted_replacement_does_not_echo_edit_notifications()
{
  TestViewer viewer;
  viewer.add_link("a", "out", "b", "in");
  auto deleted = spy(viewer, &gngui::GraphViewer::connection_deleted);
  auto completed = spy(viewer, &gngui::GraphViewer::connection_finished);
  int        requests = 0;
  viewer.connect_request = [&](const LinkEndpoints &link)
  {
    ++requests;
    VERIFY(viewer.erase_link({"a", "out", "b", "in"}));
    viewer.add_link(link.node_out, link.port_out, link.node_in, link.port_in);
  };
  viewer.drag("c", 1, "b", 0);

  COMPARE(requests, 1);
  COMPARE(viewer.get_links().size(), size_t(1));
  VERIFY((link_endpoints(viewer.get_links().front()) ==
           LinkEndpoints{"c", "out", "b", "in"}));
  COMPARE(*deleted, 0);
  COMPARE(*completed, 0);
}

void invalid_gesture_cleans_temporary_link(bool same_node)
{
  TestViewer viewer;
  int        requests = 0;
  viewer.connect_request = [&](const LinkEndpoints &) { ++requests; };
  viewer.drag("a", 1, same_node ? "a" : "b", same_node ? 0 : 1);
  COMPARE(requests, 0);
  VERIFY(viewer.get_links().empty());
  viewer.drag("a", 1, "b", 0);
  COMPARE(requests, 1);
  VERIFY(viewer.get_links().empty());
}

void selection_deletion_is_one_request(bool accept)
{
  TestViewer viewer;
  viewer.add_link("a", "out", "b", "in");
  viewer.add_link("b", "out", "c", "in");
  viewer.set_node_as_selected("a");
  viewer.set_node_as_selected("b");
  for (auto *link : viewer.get_links())
    link->setSelected(true);

  auto deleted_nodes = spy(viewer, &gngui::GraphViewer::node_deleted);
  auto deleted_links = spy(viewer, &gngui::GraphViewer::connection_deleted);
  auto selection = spy(viewer, &gngui::GraphViewer::selection_has_changed);
  int        requests = 0;
  viewer.delete_request =
      [&](const std::vector<std::string> &ids, const std::vector<LinkEndpoints> &links)
  {
    ++requests;
    COMPARE(ids.size(), size_t(2));
    COMPARE(links.size(), size_t(2));
    VERIFY(viewer.get_graphics_node_by_id("a"));
    VERIFY(viewer.get_graphics_node_by_id("b"));
    COMPARE(viewer.get_links().size(), size_t(2));
    if (accept)
    {
      // Node removal cleans incident links; subsequent explicit link erasures
      // must be harmless, even when both the node and its link were selected.
      for (const auto &id : ids)
        VERIFY(viewer.erase_node(id));
      for (const auto &link : links)
        VERIFY(!viewer.erase_link(link));
    }
  };
  viewer.delete_selection();

  COMPARE(requests, 1);
  COMPARE(viewer.get_links().size(), accept ? size_t(0) : size_t(2));
  COMPARE(viewer.get_graphics_node_by_id("a") == nullptr, accept);
  VERIFY(viewer.get_graphics_node_by_id("c"));
  COMPARE(viewer.get_graphics_node_by_id("c")->is_port_available(0), accept);
  COMPARE(*deleted_nodes, 0);
  COMPARE(*deleted_links, 0);
  VERIFY(*selection > 0);
}

void control_click_requests_deletion(bool link)
{
  TestViewer viewer;
  viewer.add_link("a", "out", "b", "in");
  viewer.resize(1000, 600);
  viewer.show();
  viewer.centerOn(200, 0);
  int requests = 0;
  viewer.delete_request =
      [&](const std::vector<std::string> &ids, const std::vector<LinkEndpoints> &links)
  {
    ++requests;
    COMPARE(ids.size(), link ? size_t(0) : size_t(1));
    COMPARE(links.size(), link ? size_t(1) : size_t(0));
  };
  const QPointF
      pos = link ? viewer.get_links().front()->path().pointAtPercent(0.5)
                 : viewer.get_graphics_node_by_id("a")->sceneBoundingRect().center();
  mouse_click(viewer.viewport(),
                    Qt::RightButton,
                    Qt::ControlModifier,
                    viewer.mapFromScene(pos));
  COMPARE(requests, 1);
  VERIFY(viewer.get_graphics_node_by_id("a"));
  COMPARE(viewer.get_links().size(), size_t(1));
}

void legacy_connection_and_replacement()
{
  TestViewer viewer;
  auto completed = spy(viewer, &gngui::GraphViewer::connection_finished);
  auto deleted = spy(viewer, &gngui::GraphViewer::connection_deleted);
  bool replaced = false;
  QObject::connect(&viewer,
                   &gngui::GraphViewer::connection_deleted,
                   &viewer,
                   [&replaced](std::string, std::string, std::string, std::string, bool flag)
                   { replaced = flag; });
  viewer.drag("b", 0, "a", 1);
  COMPARE(*completed, 1);
  COMPARE(*deleted, 0);
  viewer.drag("c", 1, "b", 0);
  COMPARE(*completed, 2);
  COMPARE(*deleted, 1);
  VERIFY(replaced); // replacement defers the legacy update
  COMPARE(viewer.get_links().size(), size_t(1));
  VERIFY((link_endpoints(viewer.get_links().front()) ==
           LinkEndpoints{"c", "out", "b", "in"}));
}

void legacy_node_deletion_notifies_once()
{
  TestViewer viewer;
  viewer.add_link("a", "out", "b", "in");
  viewer.add_link("b", "out", "c", "in");
  auto nodes = spy(viewer, &gngui::GraphViewer::node_deleted);
  auto links = spy(viewer, &gngui::GraphViewer::connection_deleted);
  viewer.set_node_as_selected("b");
  viewer.get_links().front()->setSelected(true);
  viewer.delete_selection();
  COMPARE(*nodes, 1);
  COMPARE(*links, 2);
  VERIFY(viewer.get_links().empty());
  VERIFY(!viewer.get_graphics_node_by_id("b"));
  VERIFY(viewer.get_graphics_node_by_id("c")->is_port_available(0));
}

void missing_scene_items_are_harmless()
{
  TestViewer viewer;
  VERIFY(!viewer.erase_node("missing"));
  VERIFY(!viewer.erase_link({"a", "out", "b", "in"}));
  VERIFY(viewer.erase_node("a"));
  VERIFY(!viewer.erase_node("a"));
}

void json_round_trip_restores_nodes_and_links()
{
  TestViewer source;
  source.add_link("a", "out", "b", "in");
  source.get_graphics_node_by_id("c")->setPos(123, 456);

  // through text, as an application saving to a file would do
  const QString     text = QJsonDocument(source.json_to()).toJsonString();
  const QJsonObject json = QJsonDocument::fromJson(text).object();
  COMPARE(json["nodes"].toArray().size(), 3);
  COMPARE(json["links"].toArray().size(), 1);

  // json_from clears the scene and asks the application to recreate each node
  TestViewer target;
  QObject::connect(&target,
                   &gngui::GraphViewer::new_graphics_node_request,
                   &target,
                   [&target](std::string node_id, QPointF scene_pos)
                   {
                     auto *proxy = new TestNode;
                     proxy->setParent(&target);
                     target.add_node(proxy, scene_pos, node_id);
                   });
  target.json_from(json);

  VERIFY(target.get_graphics_node_by_id("a"));
  VERIFY(target.get_graphics_node_by_id("c"));
  COMPARE(target.get_graphics_node_by_id("c")->scenePos(), QPointF(123, 456));
  COMPARE(target.get_links().size(), size_t(1));
  VERIFY((link_endpoints(target.get_links().front()) ==
          LinkEndpoints{"a", "out", "b", "in"}));
}

std::vector<std::pair<gngui::LogLevel, std::string>> logged;

void log_callback_receives_formatted_messages()
{
  const gngui::LogCallback previous = gngui::Logger::get_callback();
  logged.clear();
  gngui::Logger::set_callback([](gngui::LogLevel level, const std::string &message)
                              { logged.emplace_back(level, message); });
  gngui::Logger::log()->warn("node {} has {} ports", "a", 2);

  gngui::Logger::set_callback(nullptr);
  gngui::Logger::log()->error("dropped");

  gngui::Logger::set_callback(previous);
  COMPARE(logged.size(), size_t(1));
  VERIFY(logged.front().first == gngui::LogLevel::warn);
  COMPARE(logged.front().second, std::string("node a has 2 ports"));
}

template <typename Test, typename... Args>
void run(const std::string &name, Test test, Args... args)
{
  current_test = name;
  const int before = failures;
  test(args...);
  std::cout << (failures == before ? "PASS " : "FAIL ") << name << std::endl;
}

} // namespace

int main(int argc, char *argv[])
{
  QApplication app(argc, argv);

  GN_STYLE->viewer.add_toolbar = false;

  run("rejected_connection(output-to-input)", rejected_connection, false);
  run("rejected_connection(input-to-output)", rejected_connection, true);
  run("rejected_replacement_preserves_existing_link",
      rejected_replacement_preserves_existing_link);
  run("accepted_replacement_does_not_echo_edit_notifications",
      accepted_replacement_does_not_echo_edit_notifications);
  run("invalid_gesture_cleans_temporary_link(same-node)",
      invalid_gesture_cleans_temporary_link,
      true);
  run("invalid_gesture_cleans_temporary_link(same-direction)",
      invalid_gesture_cleans_temporary_link,
      false);
  run("selection_deletion_is_one_request(reject)", selection_deletion_is_one_request, false);
  run("selection_deletion_is_one_request(accept)", selection_deletion_is_one_request, true);
  run("control_click_requests_deletion(node)", control_click_requests_deletion, false);
  run("control_click_requests_deletion(link)", control_click_requests_deletion, true);
  run("legacy_connection_and_replacement", legacy_connection_and_replacement);
  run("legacy_node_deletion_notifies_once", legacy_node_deletion_notifies_once);
  run("missing_scene_items_are_harmless", missing_scene_items_are_harmless);
  run("json_round_trip_restores_nodes_and_links",
      json_round_trip_restores_nodes_and_links);
  run("log_callback_receives_formatted_messages",
      log_callback_receives_formatted_messages);

  std::cout << (failures ? "FAILED" : "ALL PASSED") << std::endl;
  return failures ? 1 : 0;
}
